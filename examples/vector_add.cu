#include <cuda_runtime.h>

__global__ void vectorAdd(const float *a, const float *b, float *c, int n) {
  int i = blockIdx.x * blockDim.x + threadIdx.x;
  if (i < n) {
    c[i] = a[i] + b[i];
  }
}

int main() {
  const int N = 1024;
  float *a = nullptr, *b = nullptr, *c = nullptr;
  cudaMalloc(&a, N * sizeof(float));
  cudaMalloc(&b, N * sizeof(float));
  cudaMalloc(&c, N * sizeof(float));

  vectorAdd<<<(N + 255) / 256, 256>>>(a, b, c, N);
  cudaError_t err = cudaGetLastError();
  if (err != cudaSuccess) {
    return 1;
  }

  vectorAdd<<<1, 8>>>(a, b, c, N);
  // missing explicit error check after second launch

  cudaFree(a);
  cudaFree(b);
  cudaFree(c);
  return 0;
}
