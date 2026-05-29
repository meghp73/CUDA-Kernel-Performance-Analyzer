#pragma once

#include <string>

namespace ckpa {

struct KernelInfo {
  std::string name;
  std::string file;
  unsigned line = 0;
  unsigned column = 0;
  std::string kind;
  unsigned paramCount = 0;
  bool usesSharedMemory = false;
  bool usesSyncthreads = false;
  bool usesThreadIdx = false;
  bool usesBlockIdx = false;
  bool usesBlockDim = false;
  bool usesGridDim = false;
  unsigned loopCount = 0;
  unsigned branchCount = 0;
  unsigned arrayAccessCount = 0;
  unsigned globalMemoryAccessCount = 0;
  std::string snippet;
};

} // namespace ckpa
