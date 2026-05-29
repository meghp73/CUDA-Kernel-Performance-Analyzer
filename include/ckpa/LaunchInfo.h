#pragma once

#include <string>

namespace ckpa {

struct LaunchInfo {
  std::string kernelName;
  std::string file;
  unsigned line = 0;
  unsigned column = 0;
  std::string gridExpr;
  std::string blockExpr;
  std::string sharedMemExpr;
  std::string streamExpr;
  unsigned argCount = 0;
  bool hasErrorCheck = false;
  std::string snippet;
};

} // namespace ckpa
