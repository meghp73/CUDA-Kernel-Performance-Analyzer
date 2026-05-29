#include <cuda_runtime.h>

__global__ void coalescedAccess(const float *data, float *out, int n) {
  int tid = blockIdx.x * blockDim.x + threadIdx.x;
  if (tid < n) {
    out[tid] = data[tid] * 2.0f;
  }
}

__global__ void irregularAccess(const float *data, float *out, int n) {
  int tid = blockIdx.x * blockDim.x + threadIdx.x;
  if (tid < n) {
    int idx = (tid % 4 == 0) ? tid : n - tid;
    out[tid] = data[idx] * 2.0f;
  }
}

int main() {
  const int N = 512;
  float *data = nullptr, *out = nullptr;
  cudaMalloc(&data, N * sizeof(float));
  cudaMalloc(&out, N * sizeof(float));

  coalescedAccess<<<N / 128, 128>>>(data, out, N);
  irregularAccess<<<N / 128, 128>>>(data, out, N);

  cudaDeviceSynchronize();
  cudaFree(data);
  cudaFree(out);
  return 0;
}
