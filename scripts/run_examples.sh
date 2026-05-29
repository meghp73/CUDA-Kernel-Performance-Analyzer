#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cd build
cmake ..
cmake --build . -j
./ckpa ../examples/vector_add.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
./ckpa ../examples/matrix_mul_naive.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
./ckpa ../examples/reduction_naive.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
./ckpa ../examples/memory_access_patterns.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
