#include "ckpa/TextReporter.h"
#include "ckpa/SourceUtils.h"
#include <sstream>

namespace ckpa {

static std::string renderKernel(const KernelInfo &kernel) {
  std::ostringstream out;
  out << "Kernel: " << kernel.name << " @ " << kernel.file << ":" << kernel.line << "\n";
  out << "  kind=" << kernel.kind << " params=" << kernel.paramCount;
  out << " threads={" << (kernel.usesThreadIdx ? "threadIdx" : "") << (kernel.usesBlockIdx ? ",blockIdx" : "") << "}";
  out << " loops=" << kernel.loopCount << " branches=" << kernel.branchCount;
  out << " arrayAccesses=" << kernel.arrayAccessCount << "\n";
  return out.str();
}

static std::string renderLaunch(const LaunchInfo &launch) {
  std::ostringstream out;
  out << "Launch: " << launch.kernelName << " @ " << launch.file << ":" << launch.line << "\n";
  out << "  grid=" << (launch.gridExpr.empty() ? "<unknown>" : launch.gridExpr);
  out << " block=" << (launch.blockExpr.empty() ? "<unknown>" : launch.blockExpr);
  if (!launch.sharedMemExpr.empty())
    out << " sharedMem=" << launch.sharedMemExpr;
  if (!launch.streamExpr.empty())
    out << " stream=" << launch.streamExpr;
  out << " args=" << launch.argCount << "\n";
  return out.str();
}

std::string TextReporter::render(const AnalyzerResult &result) {
  std::ostringstream out;
  if (!result.kernels.empty()) {
    out << "Detected kernels:\n";
    for (auto &kernel : result.kernels)
      out << renderKernel(kernel);
    out << "\n";
  }
  if (!result.launches.empty()) {
    out << "Detected launches:\n";
    for (auto &launch : result.launches)
      out << renderLaunch(launch);
    out << "\n";
  }
  if (result.diagnostics.empty()) {
    out << "No diagnostics found.\n";
    return out.str();
  }
  for (auto &diag : result.diagnostics) {
    out << diag.file << ":" << diag.line << ":" << diag.column << " [" << severityName(diag.severity) << "] " << diag.code << "\n";
    out << diag.message << "\n";
    if (!diag.suggestion.empty())
      out << "Suggestion: " << diag.suggestion << "\n";
    if (!diag.snippet.empty())
      out << diag.snippet << "\n";
    out << "\n";
  }
  return out.str();
}

} // namespace ckpa
