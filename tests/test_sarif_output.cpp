#include "test_functions.h"
#include "test_utils.h"
#include <cassert>
#include <iostream>

bool testSarifOutput() {
  std::string output = runCommand("../ckpa ../examples/vector_add.cu --format=sarif --checks=all -- --cuda-gpu-arch=sm_80 -std=c++17");
  bool passed = contains(output, "\"$schema\"") && contains(output, "\"ruleId\"") && contains(output, "CKPA010");
  if (!passed) {
    std::cerr << "testSarifOutput failed:\n" << output << "\n";
  }
  return passed;
}
