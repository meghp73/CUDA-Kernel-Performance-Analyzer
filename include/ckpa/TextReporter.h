#pragma once

#include <string>

#include "ckpa/Analyzer.h"

namespace ckpa {

class TextReporter {
public:
  static std::string render(const AnalyzerResult &result);
};

} // namespace ckpa
