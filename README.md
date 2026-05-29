# CUDA Kernel Performance Analyzer

**A LLVM/Clang LibTooling-based static CUDA analysis engine for source-level kernel performance diagnostics.**

`ckpa` parses CUDA C++ source, identifies kernels and launch sites, and emits compile-time diagnostics for thread indexing, shared-memory usage, launch configuration, and synchronization patterns.

## Repository description

Static analysis tool for CUDA kernel source, using Clang AST matchers to identify potential performance and correctness concerns before runtime.

## Highlights

- Detects CUDA kernel functions and launch expressions from `.cu`/`.cuh` sources
- Uses LLVM/Clang LibTooling and AST matchers to inspect CUDA-specific constructs
- Produces text, JSON, and SARIF-compatible diagnostic output
- Supports `compile_commands.json`-driven analysis for real build environments
- Includes integration tests and example CUDA workloads for verification

## Requirements

- LLVM/Clang development packages with LibTooling support
- CUDA toolkit headers for parsing runtime API includes
- CMake 3.15 or newer

## Build

```bash
git clone https://github.com/meghp73/CUDA-Kernel-Performance-Analyzer
cd cuda-kernel-performance-analyzer
mkdir -p build
cd build
cmake ..
cmake --build . -j
```

If LLVM/Clang are installed in a nonstandard location:

```bash
cmake .. -DLLVM_DIR=/path/to/llvm/lib/cmake/llvm -DClang_DIR=/path/to/llvm/lib/cmake/clang
cmake --build . -j
```

On macOS with Homebrew:

```bash
brew install llvm
cmake .. -DLLVM_DIR=/opt/homebrew/opt/llvm/lib/cmake/llvm -DClang_DIR=/opt/homebrew/opt/llvm/lib/cmake/clang
cmake --build . -j
```

Or set environment variables before configuring:

```bash
export LLVM_DIR=/opt/homebrew/opt/llvm/lib/cmake/llvm
export Clang_DIR=/opt/homebrew/opt/llvm/lib/cmake/clang
cmake ..
```

## Usage

Analyze a CUDA source file with text output:

```bash
./ckpa examples/vector_add.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
```

Use JSON output for machine-readable integration:

```bash
./ckpa examples/vector_add.cu --format=json -- --cuda-gpu-arch=sm_80 -std=c++17
```

Generate SARIF output for code-scanning pipelines:

```bash
./ckpa examples/vector_add.cu --format=sarif -- --cuda-gpu-arch=sm_80 -std=c++17
```

Analyze using an existing compilation database:

```bash
./ckpa examples/vector_add.cu --build-path=build --format=text
```

## Example terminal output

```bash
$ ./ckpa examples/vector_add.cu --format=text -- --cuda-gpu-arch=sm_80 -std=c++17
[ckpa] scanning examples/vector_add.cu
[ckpa] CKPA001: Kernel 'vectorAdd' uses threadIdx without explicit boundary checks
[ckpa] CKPA005: Launch configuration is static but may underutilize compute resources
[ckpa] CKPA009: Shared memory use detected; verify `__syncthreads()` ordering
```

## Project structure

- `include/ckpa/` — public interfaces and shared data structures
- `src/` — analyzer implementation, reporters, and CLI
- `examples/` — CUDA samples for kernel/launch diagnostics
- `tests/` — integration test cases and CTest configuration
- `docs/` — design notes, diagnostics catalog, and resume bullets
- `scripts/` — helper scripts for examples and formatting

## Limitations

- Static source analysis only; does not execute CUDA kernels or measure runtime behavior
- Diagnostics are heuristic and rely on AST patterns, not full GPU runtime semantics
- Launch expression parsing may be conservative for complex template or macro-generated calls
- Memory-access and divergence heuristics are approximations, not formal proof of correctness
- Does not currently model full CUDA occupancy or warp-level hardware behavior

## Future work

- Integrate MLIR frontend analysis to improve kernel and launch representation
- Add CUDA occupancy modeling to estimate active thread/block utilization
- Expand SARIF output with richer rule metadata and `help` entries
- Improve `compile_commands.json` support for more complex build directories
- Add HTML or rich report generation for developer review

## Testing

```bash
cd build
cmake --build . -j
ctest --output-on-failure
```

This repository includes integration tests that validate kernel detection, launch parsing, JSON serialization, and SARIF-compatible output.
