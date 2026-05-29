#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testKernelDetection() {
  std::string output = runCommand("../ckpa ../examples/vector_add.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "Detected kernels") && contains(output, "vectorAdd");
  if (!passed) {
    std::cerr << "testKernelDetection failed:\n" << output << "\n";
  }
  return passed;
}
