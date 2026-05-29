#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testDiagnostics() {
  std::string output = runCommand("../ckpa ../examples/reduction_naive.cu --format=json -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "CKPA005") && contains(output, "CKPA010");
  if (!passed) {
    std::cerr << "testDiagnostics failed:\n" << output << "\n";
  }
  return passed;
}
