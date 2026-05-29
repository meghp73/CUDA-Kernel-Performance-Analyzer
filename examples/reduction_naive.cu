#include <cuda_runtime.h>

__global__ void reductionShared(const float *input, float *output, int n) {
  extern __shared__ float shared[];
  int tid = threadIdx.x;
  int i = blockIdx.x * (blockDim.x * 2) + threadIdx.x;

  shared[tid] = (i < n) ? input[i] : 0.0f;
  if (i + blockDim.x < n)
    shared[tid] += input[i + blockDim.x];
  __syncthreads();

  for (int stride = blockDim.x / 2; stride > 0; stride >>= 1) {
    if (tid < stride) {
      shared[tid] += shared[tid + stride];
    }
    __syncthreads();
  }

  if (tid == 0)
    output[blockIdx.x] = shared[0];
}

__global__ void reductionDanger(const float *input, float *output, int n) {
  extern __shared__ float shared[];
  int tid = threadIdx.x;
  int i = blockIdx.x * (blockDim.x * 2) + threadIdx.x;

  shared[tid] = (i < n) ? input[i] : 0.0f;
  if (i + blockDim.x < n)
    shared[tid] += input[i + blockDim.x];

  for (int stride = blockDim.x / 2; stride > 0; stride >>= 1) {
    if (tid < stride) {
      shared[tid] += shared[tid + stride];
    }
  }

  if (tid == 0)
    output[blockIdx.x] = shared[0];
}

int main() {
  const int N = 1024;
  float *input = nullptr, *output = nullptr;
  cudaMalloc(&input, N * sizeof(float));
  cudaMalloc(&output, (N / 256) * sizeof(float));

  reductionShared<<<N / 512, 256, 256 * sizeof(float)>>>(input, output, N);
  reductionDanger<<<N / 512, 256, 256 * sizeof(float)>>>(input, output, N);

  cudaDeviceSynchronize();
  cudaFree(input);
  cudaFree(output);
  return 0;
}
