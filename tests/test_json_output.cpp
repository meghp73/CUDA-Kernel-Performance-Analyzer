#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testJsonOutput() {
  std::string output = runCommand("../ckpa ../examples/vector_add.cu --format=json --checks=all -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "\"kernels\"") && contains(output, "\"launches\"") && contains(output, "\"diagnostics\"") && contains(output, "CKPA010");
  if (!passed) {
    std::cerr << "testJsonOutput failed:\n" << output << "\n";
  }
  return passed;
}
