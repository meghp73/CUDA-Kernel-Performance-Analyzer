# Diagnostics

| Code | Severity | Description | Example | Suggested fix |
|------|----------|-------------|---------|---------------|
| CKPA001 | WARNING | Kernel appears not to use thread/block indices; may underutilize parallelism. | Kernel without `threadIdx` or `blockIdx` usage | Add thread/block indexing calculations for per-thread work distribution. |
| CKPA002 | WARNING | Suspicious single-thread kernel behavior detected. | `__global__` kernel with few indexing references | Ensure kernel work is partitioned across threads rather than executed serially. |
| CKPA003 | WARNING | Heavy branching detected inside kernel; may cause warp divergence. | Kernel with multiple `if`, `switch`, or conditional operators | Simplify control flow or restructure conditions to reduce divergence. |
| CKPA004 | INFO | Kernel contains loops; review workload distribution. | Kernel with `for`, `while`, or `do` loops | Consider offloading repeated work across more threads. |
| CKPA005 | WARNING | Shared memory used without visible `__syncthreads()`. | Kernel declares `__shared__` and omits barriers | Add `__syncthreads()` after shared-memory writes before dependent reads. |
| CKPA006 | INFO | Synchronization is used; verify barrier safety. | Kernel calls `__syncthreads()` | Confirm all threads in the block reach the barrier. |
| CKPA007 | WARNING | Possible non-coalesced memory access pattern detected. | Array indexing uses block index without thread index | Inspect indexing and prefer thread-indexed contiguous accesses. |
| CKPA008 | WARNING | Block size literal larger than typical CUDA limits. | `<<<grid, 2048>>>` | Verify block size does not exceed hardware limitations. |
| CKPA009 | INFO | Block size is smaller than one warp. | `<<<grid, 16>>>` | Consider using a larger block size to improve occupancy. |
| CKPA010 | WARNING | Kernel launch is not followed by visible CUDA error checking. | Launch missing `cudaGetLastError()` or sync call | Add explicit CUDA error checking after the kernel launch. |
