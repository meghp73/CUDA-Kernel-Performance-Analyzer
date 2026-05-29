#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testMemoryAccessPatterns() {
  std::string output = runCommand("../ckpa ../examples/memory_access_patterns.cu --format=text --checks=memory -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "Detected kernels") && contains(output, "coalescedAccess") && contains(output, "irregularAccess");
  if (!passed) {
    std::cerr << "testMemoryAccessPatterns failed:\n" << output << "\n";
  }
  return passed;
}
