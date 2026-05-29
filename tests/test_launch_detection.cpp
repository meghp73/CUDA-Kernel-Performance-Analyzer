#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testLaunchDetection() {
  std::string output = runCommand("../ckpa ../examples/matrix_mul_naive.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "Detected launches") && contains(output, "matrixMulNaive");
  if (!passed) {
    std::cerr << "testLaunchDetection failed:\n" << output << "\n";
  }
  return passed;
}
