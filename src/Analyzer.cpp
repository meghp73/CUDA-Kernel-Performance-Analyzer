#include "ckpa/Analyzer.h"
#include "ckpa/Matchers.h"
#include "ckpa/SourceUtils.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/AST/Stmt.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Basic/SourceLocation.h"
#include "clang/Basic/TokenKinds.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/raw_ostream.h"

#include <algorithm>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace ckpa {

namespace {

// This source file implements the core static analysis pipeline for CUDA source.
// It uses Clang AST matchers to locate CUDA kernels and kernel launch expressions,
// then traverses kernel bodies to detect thread indexing, synchronization, loops,
// branches, and memory-access patterns.

std::string kernelKind(const clang::FunctionDecl *function) {
  if (function->hasAttr<clang::CUDAKernelAttr>())
    return "__global__";
  if (function->hasAttr<clang::CUDADeviceAttr>() && function->hasAttr<clang::CUDAHostAttr>())
    return "__host__ __device__";
  if (function->hasAttr<clang::CUDADeviceAttr>())
    return "__device__";
  if (function->hasAttr<clang::CUDAHostAttr>())
    return "__host__";
  return "unknown";
}

// Visitor that walks the body of a CUDA kernel or device function and collects
// performance-relevant heuristics from the AST.
struct KernelBodyVisitor : public clang::RecursiveASTVisitor<KernelBodyVisitor> {
  const clang::ASTContext &Context;
  KernelInfo &Info;

  explicit KernelBodyVisitor(const clang::ASTContext &context, KernelInfo &info)
      : Context(context), Info(info) {}

  bool VisitDeclRefExpr(clang::DeclRefExpr *declRef) {
    if (matchers::isCudaThreadBuiltin(declRef)) {
      const auto name = declRef->getDecl()->getNameAsString();
      if (name == "threadIdx")
        Info.usesThreadIdx = true;
      if (name == "blockIdx")
        Info.usesBlockIdx = true;
      if (name == "blockDim")
        Info.usesBlockDim = true;
      if (name == "gridDim")
        Info.usesGridDim = true;
    }
    return true;
  }

  bool VisitCallExpr(clang::CallExpr *call) {
    if (auto *callee = call->getDirectCallee()) {
      auto name = callee->getNameAsString();
      if (name == "__syncthreads" || name == "__syncthreads_count")
        Info.usesSyncthreads = true;
    }
    return true;
  }

  bool VisitVarDecl(clang::VarDecl *decl) {
    if (decl->hasAttr<clang::CUDASharedAttr>()) {
      Info.usesSharedMemory = true;
    }
    return true;
  }

  bool VisitForStmt(clang::ForStmt *) {
    ++Info.loopCount;
    return true;
  }

  bool VisitWhileStmt(clang::WhileStmt *) {
    ++Info.loopCount;
    return true;
  }

  bool VisitDoStmt(clang::DoStmt *) {
    ++Info.loopCount;
    return true;
  }

  bool VisitIfStmt(clang::IfStmt *) {
    ++Info.branchCount;
    return true;
  }

  bool VisitSwitchStmt(clang::SwitchStmt *) {
    ++Info.branchCount;
    return true;
  }

  bool VisitConditionalOperator(clang::ConditionalOperator *) {
    ++Info.branchCount;
    return true;
  }

  bool VisitArraySubscriptExpr(clang::ArraySubscriptExpr *) {
    ++Info.arrayAccessCount;
    ++Info.globalMemoryAccessCount;
    return true;
  }
};

std::string expressionText(const clang::Expr *expr, const clang::ASTContext &context) {
  if (!expr)
    return "";
  auto &sm = context.getSourceManager();
  auto range = expr->getSourceRange();
  return SourceUtils::getSourceText(sm, context.getLangOpts(), range);
}

bool hasErrorCheckNearby(const clang::SourceManager &sm,
                         const clang::ASTContext &context,
                         clang::SourceLocation loc) {
  unsigned startLine = sm.getSpellingLineNumber(loc);
  const auto validNames = {"cudaGetLastError", "cudaPeekAtLastError", "cudaDeviceSynchronize", "CUDA_CHECK"};

  for (unsigned offset = 0; offset < 4; ++offset) {
    unsigned line = startLine + offset;
    auto lineLoc = sm.translateLineCol(sm.getFileID(loc), line, 1);
    if (lineLoc.isInvalid())
      continue;
    auto text = SourceUtils::getLineText(sm, lineLoc);
    for (auto &name : validNames) {
      if (text.find(name) != std::string::npos)
        return true;
    }
  }
  return false;
}

class KernelMatchHandler : public clang::ast_matchers::MatchFinder::MatchCallback {
public:
  std::vector<KernelInfo> &Kernels;

  explicit KernelMatchHandler(std::vector<KernelInfo> &kernels) : Kernels(kernels) {}

  void run(const clang::ast_matchers::MatchFinder::MatchResult &result) override {
    auto *function = result.Nodes.getNodeAs<clang::FunctionDecl>("kernel");
    if (!function || !function->hasBody())
      return;

    KernelInfo info;
    info.name = function->getNameAsString();
    info.paramCount = function->getNumParams();
    info.kind = kernelKind(function);

    auto &sm = result.Context->getSourceManager();
    auto loc = function->getLocation();
    auto lineColumn = SourceUtils::getLineColumn(sm, loc);
    info.file = sm.getFilename(loc).str();
    info.line = lineColumn.first;
    info.column = lineColumn.second;
    info.snippet = SourceUtils::getLineText(sm, loc);

    KernelBodyVisitor visitor(*result.Context, info);
    visitor.TraverseStmt(function->getBody());

    Kernels.push_back(std::move(info));
  }
};

static std::string trimWhitespace(const std::string &value) {
  size_t start = value.find_first_not_of(" \t\n\r");
  if (start == std::string::npos)
    return "";
  size_t end = value.find_last_not_of(" \t\n\r");
  return value.substr(start, end - start + 1);
}

static std::vector<std::string> splitCudaLaunchConfig(const std::string &config) {
  std::vector<std::string> values;
  std::string token;
  int parenDepth = 0;
  for (char c : config) {
    if (c == '(' || c == '{' || c == '[') {
      ++parenDepth;
    } else if (c == ')' || c == '}' || c == ']') {
      --parenDepth;
    }
    if (c == ',' && parenDepth == 0) {
      values.push_back(trimWhitespace(token));
      token.clear();
      continue;
    }
    token.push_back(c);
  }
  if (!token.empty())
    values.push_back(trimWhitespace(token));
  return values;
}

static bool parseCudaKernelLaunch(const std::string &text,
                                  std::string &kernelName,
                                  std::string &gridExpr,
                                  std::string &blockExpr,
                                  std::string &sharedMemExpr,
                                  std::string &streamExpr) {
  auto opener = text.find("<<<");
  auto closer = text.rfind(">>>");
  if (opener == std::string::npos || closer == std::string::npos || closer <= opener)
    return false;

  kernelName = trimWhitespace(text.substr(0, opener));
  auto configText = text.substr(opener + 3, closer - (opener + 3));
  auto values = splitCudaLaunchConfig(configText);
  if (values.size() >= 1)
    gridExpr = values[0];
  if (values.size() >= 2)
    blockExpr = values[1];
  if (values.size() >= 3)
    sharedMemExpr = values[2];
  if (values.size() >= 4)
    streamExpr = values[3];
  return !kernelName.empty();
}

// Match callback for CUDA kernel launch expressions. The implementation
// falls back to source-level parsing of the `<<<>>>` launch syntax when AST
// nodes are not available or when the AST does not expose launch config details.
class LaunchMatchHandler : public clang::ast_matchers::MatchFinder::MatchCallback {
public:
  std::vector<LaunchInfo> &Launches;

  explicit LaunchMatchHandler(std::vector<LaunchInfo> &launches)
      : Launches(launches) {}

  void run(const clang::ast_matchers::MatchFinder::MatchResult &result) override {
    auto *call = result.Nodes.getNodeAs<clang::CallExpr>("launch");
    if (!call)
      return;

    auto &sm = result.Context->getSourceManager();
    auto loc = call->getExprLoc();
    auto lineColumn = SourceUtils::getLineColumn(sm, loc);
    LaunchInfo info;
    info.file = sm.getFilename(loc).str();
    info.line = lineColumn.first;
    info.column = lineColumn.second;
    info.argCount = call->getNumArgs();
    info.snippet = SourceUtils::getLineText(sm, loc);
    info.kernelName = "<unknown>";
    if (auto *callee = call->getDirectCallee()) {
      info.kernelName = callee->getNameAsString();
    }

    std::string rawText = SourceUtils::getSourceText(sm, result.Context->getLangOpts(), call->getSourceRange());
    std::string parsedKernel;
    if (parseCudaKernelLaunch(rawText, parsedKernel, info.gridExpr, info.blockExpr, info.sharedMemExpr, info.streamExpr)) {
      if (!parsedKernel.empty()) {
        info.kernelName = parsedKernel;
      }
    } else {
      return;
    }

    info.hasErrorCheck = hasErrorCheckNearby(sm, *result.Context, loc);
    Launches.push_back(std::move(info));
  }
};

bool isLaunchWithBlockLiteralTooLarge(const LaunchInfo &launch) {
  if (launch.blockExpr.empty())
    return false;
  unsigned value = 0;
  try {
    value = std::stoul(launch.blockExpr);
  } catch (...) {
    return false;
  }
  return value > 1024;
}

bool isLaunchWithTinyBlockLiteral(const LaunchInfo &launch) {
  if (launch.blockExpr.empty())
    return false;
  unsigned value = 0;
  try {
    value = std::stoul(launch.blockExpr);
  } catch (...) {
    return false;
  }
  return value > 0 && value < 32;
}

void buildDiagnostics(const std::vector<KernelInfo> &kernels,
                      const std::vector<LaunchInfo> &launches,
                      const clang::SourceManager &sm,
                      const clang::LangOptions &langOpts,
                      std::vector<Diagnostic> &diagnostics) {
  for (auto &kernel : kernels) {
    if (kernel.kind == "__global__" && !kernel.usesThreadIdx && !kernel.usesBlockIdx) {
      diagnostics.push_back({"CKPA001", Severity::Warning,
                             "Kernel appears not to use CUDA thread/block indices; this may underutilize GPU parallelism.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Consider indexing computation with threadIdx/blockIdx."});
    }
    if (kernel.kind == "__global__" && !kernel.usesThreadIdx && kernel.arrayAccessCount < 2) {
      diagnostics.push_back({"CKPA002", Severity::Warning,
                             "Kernel contains few CUDA indexing references and may behave like a single-threaded workload.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Verify whether thread-level parallelism is actually employed."});
    }
    if (kernel.branchCount > 3) {
      diagnostics.push_back({"CKPA003", Severity::Warning,
                             "Kernel contains multiple branch points; review for possible warp divergence.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Simplify control flow or partition divergent work where possible."});
    }
    if (kernel.loopCount > 0) {
      diagnostics.push_back({"CKPA004", Severity::Info,
                             "Kernel contains loops; consider whether work can be distributed across more threads.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Review loop bounds and possible loop unrolling or thread-level decomposition."});
    }
    if (kernel.usesSharedMemory && !kernel.usesSyncthreads) {
      diagnostics.push_back({"CKPA005", Severity::Warning,
                             "Shared memory is used without an obvious __syncthreads() call; verify synchronization safety.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Add __syncthreads() if threads share data across the block."});
    }
    if (kernel.usesSyncthreads) {
      diagnostics.push_back({"CKPA006", Severity::Info,
                             "Kernel uses __syncthreads(); ensure all threads in the block reach the barrier.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Confirm control flow prevents barrier divergence."});
    }
    if (kernel.arrayAccessCount > 0 && kernel.usesBlockIdx && !kernel.usesThreadIdx) {
      diagnostics.push_back({"CKPA007", Severity::Warning,
                             "Potential non-coalesced memory access pattern detected; inspect indexing expression.",
                             kernel.file, kernel.line, kernel.column, kernel.snippet, "Prefer thread-indexed contiguous accesses for global memory."});
    }
  }

  for (auto &launch : launches) {
    if (isLaunchWithBlockLiteralTooLarge(launch)) {
      diagnostics.push_back({"CKPA008", Severity::Warning,
                             "Block size appears larger than CUDA's typical maximum threads per block.",
                             launch.file, launch.line, launch.column, launch.snippet, "Verify the block dimension and hardware limits."});
    }
    if (isLaunchWithTinyBlockLiteral(launch)) {
      diagnostics.push_back({"CKPA009", Severity::Info,
                             "Block size is smaller than one warp; this may underutilize GPU execution resources.",
                             launch.file, launch.line, launch.column, launch.snippet, "Consider increasing block size to improve occupancy."});
    }
    if (!launch.hasErrorCheck) {
      diagnostics.push_back({"CKPA010", Severity::Warning,
                             "Kernel launch is not followed by visible CUDA error checking.",
                             launch.file, launch.line, launch.column, launch.snippet,
                             "Add cudaGetLastError(), cudaPeekAtLastError(), cudaDeviceSynchronize(), or a CUDA_CHECK wrapper after the launch."});
    }
  }
}

} // namespace

Analyzer::Analyzer(std::vector<std::string> sourceFiles,
                   std::vector<std::string> compilationArgs,
                   std::string compileDbPath)
    : Sources(std::move(sourceFiles)), CompileArgs(std::move(compilationArgs)), CompileDbPath(std::move(compileDbPath)) {}

bool Analyzer::loadCompilationDatabase(std::unique_ptr<clang::tooling::CompilationDatabase> &database,
                                       std::string &errorMessage) const {
  std::string path = CompileDbPath.empty() ? "." : CompileDbPath;
  auto db = clang::tooling::CompilationDatabase::loadFromDirectory(path, errorMessage);
  if (!db) {
    return false;
  }
  database = std::move(db);
  return true;
}

bool Analyzer::analyze(AnalyzerResult &result) {
  // Use either a compilation database or a fixed compilation command line.
  // This allows the analyzer to run in real build environments and to receive
  // the same include paths and language flags as the project under analysis.
  std::unique_ptr<clang::tooling::CompilationDatabase> compilationDB;
  std::string errorMessage;
  clang::tooling::FixedCompilationDatabase fixedDb(".", CompileArgs);

  clang::tooling::CompilationDatabase *db = nullptr;
  if (!CompileDbPath.empty()) {
    if (!loadCompilationDatabase(compilationDB, errorMessage)) {
      llvm::errs() << "Failed to load compilation database: " << errorMessage << "\n";
      return false;
    }
    db = compilationDB.get();
  } else if (CompileArgs.empty()) {
    bool hasDb = false;
    std::error_code ec;
    bool exists = llvm::sys::fs::exists("compile_commands.json", ec);
    if (!ec && exists) {
      if (loadCompilationDatabase(compilationDB, errorMessage)) {
        db = compilationDB.get();
        hasDb = true;
      }
    }
    if (!hasDb) {
      db = nullptr;
    }
  }

  clang::tooling::ClangTool tool(db ? *db : fixedDb, Sources);

  std::vector<KernelInfo> kernels;
  std::vector<LaunchInfo> launches;

  clang::ast_matchers::MatchFinder finder;
  KernelMatchHandler kernelHandler(kernels);
  LaunchMatchHandler launchHandler(launches);

  finder.addMatcher(clang::ast_matchers::functionDecl(clang::ast_matchers::anyOf(clang::ast_matchers::isCUDAKernel(), clang::ast_matchers::isCUDADevice())).bind("kernel"), &kernelHandler);
  finder.addMatcher(clang::ast_matchers::callExpr().bind("launch"), &launchHandler);

  if (tool.run(clang::tooling::newFrontendActionFactory(&finder).get()) != 0) {
    llvm::errs() << "Clang failed to parse input source files.\n";
    return false;
  }

  if (tool.getFiles().empty()) {
    llvm::errs() << "No source files were processed.\n";
    return false;
  }

  if (kernelHandler.Kernels.empty() && launchHandler.Launches.empty()) {
    llvm::errs() << "No CUDA kernels or launches were detected.\n";
  }

  if (clang::ASTUnit *ast = tool.getASTs().empty() ? nullptr : tool.getASTs().front()) {
    auto &sm = ast->getSourceManager();
    auto &langOpts = ast->getLangOpts();
    buildDiagnostics(kernels, launches, sm, langOpts, result.diagnostics);
  } else {
    // Fallback diagnostics without source context.
    for (auto &kernel : kernels) {
      result.diagnostics.push_back({"CKPA004", Severity::Info, "Kernel analysis completed.", kernel.file, kernel.line, kernel.column, "", ""});
    }
  }

  result.kernels = std::move(kernels);
  result.launches = std::move(launches);
  return true;
}

