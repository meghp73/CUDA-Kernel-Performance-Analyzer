# Architecture

## Overview

`CUDA Kernel Performance Analyzer` is a static analysis tool built on top of LLVM/Clang LibTooling. It parses CUDA C++ source files and inspects CUDA-specific AST nodes to identify kernels, device functions, and kernel launch expressions.

## Frontend integration

The tool uses `clang::tooling::ClangTool` to run a custom AST matcher pipeline over source files. The frontend parses `.cu` and `.cuh` code with the same Clang parser used by the compiler, including CUDA language extensions.

## AST matchers and metadata collection

- Kernel detection uses `functionDecl(isCUDAKernel() || isCUDADevice())`.
- Launch detection uses `cudaKernelCallExpr()` when available and falls back to source-level parsing of `<<< >>>` syntax when the AST interface is not available.
- A recursive AST visitor inspects kernel bodies for:
  - CUDA built-in indexing variables (`threadIdx`, `blockIdx`, `blockDim`, `gridDim`)
  - `__syncthreads()` calls
  - loops and branch statements
  - array subscript expressions
  - shared memory declarations

## Diagnostic generation

Diagnostics are generated from collected kernel and launch metadata. The tool emits severity levels (`INFO`, `WARNING`, `ERROR`) and includes location information for each issue. Examples of diagnostics include missing thread indexing, shared memory without synchronization, potential non-coalesced access, and missing kernel launch error checking.

## Reporters

- `TextReporter` formats diagnostics and analysis summaries for console output.
- `JsonReporter` serializes results into JSON.
- `JsonReporter::renderSarif()` provides SARIF-compatible output for code scanning tools.

## Compilation database support

The analyzer supports `compile_commands.json` when provided via `--build-path` or discovered in the current directory at runtime. This allows source files to be analyzed with the exact compiler arguments used by a build system.

## Clang-version limitations

Some Clang releases expose richer CUDA AST nodes than others. When `CUDAKernelCallExpr` is not available, the analyzer still attempts a fallback by parsing `<<< >>>` kernel launch syntax from source text. This makes the tool more portable across LLVM/Clang versions, but it remains a static heuristic rather than a full semantic model.

## Limitations

- This tool performs static analysis only. It does not measure actual runtime performance.
- Launch expression evaluation is heuristic and does not execute CUDA code.
- Some CUDA semantics, such as pointer aliasing and kernel argument inference, are not fully modeled.
- SARIF output is a simple representation for integration and may require adaptation for full policy compliance.
