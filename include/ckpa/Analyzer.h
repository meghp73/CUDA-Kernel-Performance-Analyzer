#pragma once

#include <memory>
#include <string>
#include <vector>

#include "ckpa/Diagnostic.h"
#include "ckpa/KernelInfo.h"
#include "ckpa/LaunchInfo.h"

namespace clang {
namespace tooling {
class CompilationDatabase;
}
}

namespace ckpa {

struct AnalyzerResult {
  std::vector<KernelInfo> kernels;
  std::vector<LaunchInfo> launches;
  std::vector<Diagnostic> diagnostics;
};

class Analyzer {
public:
  Analyzer(std::vector<std::string> sourceFiles,
           std::vector<std::string> compilationArgs,
           std::string compileDbPath = "");

  bool analyze(AnalyzerResult &result);

private:
  std::vector<std::string> Sources;
  std::vector<std::string> CompileArgs;
  std::string CompileDbPath;

  bool loadCompilationDatabase(std::unique_ptr<clang::tooling::CompilationDatabase> &database,
                               std::string &errorMessage) const;
};

} // namespace ckpa
