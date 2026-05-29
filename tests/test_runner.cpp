#include "test_functions.h"
#include <iostream>

int main() {
  bool allPassed = true;

  allPassed &= testKernelDetection();
  allPassed &= testLaunchDetection();
  allPassed &= testDiagnostics();
  allPassed &= testMemoryAccessPatterns();
  allPassed &= testJsonOutput();
  allPassed &= testSarifOutput();

  if (!allPassed) {
    std::cerr << "Some tests failed.\n";
    return 1;
  }

  std::cout << "All CKPA tests passed.\n";
  return 0;
}
