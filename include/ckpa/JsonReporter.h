#pragma once

#include <string>

#include "ckpa/Analyzer.h"
#include "ckpa/Diagnostic.h"
#include "ckpa/KernelInfo.h"
#include "ckpa/LaunchInfo.h"

namespace ckpa {

class JsonReporter {
public:
  static std::string render(const AnalyzerResult &result);
  static std::string renderSarif(const AnalyzerResult &result);
};

} // namespace ckpa
