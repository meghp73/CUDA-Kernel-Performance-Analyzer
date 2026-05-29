#pragma once

#include <string>

namespace ckpa {

enum class Severity {
  Info,
  Warning,
  Error,
};

inline const char *severityName(Severity s) {
  switch (s) {
  case Severity::Info:
    return "INFO";
  case Severity::Warning:
    return "WARNING";
  case Severity::Error:
    return "ERROR";
  }
  return "UNKNOWN";
}

struct Diagnostic {
  std::string code;
  Severity severity = Severity::Info;
  std::string message;
  std::string file;
  unsigned line = 0;
  unsigned column = 0;
  std::string snippet;
  std::string suggestion;
};

} // namespace ckpa
