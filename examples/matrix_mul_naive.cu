#include <cuda_runtime.h>

__global__ void matrixMulNaive(const float *A, const float *B, float *C, int M, int N, int K) {
  int row = blockIdx.y * blockDim.y + threadIdx.y;
  int col = blockIdx.x * blockDim.x + threadIdx.x;

  if (row < M && col < N) {
    float value = 0.0f;
    for (int e = 0; e < K; ++e) {
      value += A[row * K + e] * B[e * N + col];
    }
    C[row * N + col] = value;
  }
}

int main() {
  const int M = 128, N = 128, K = 128;
  float *A = nullptr, *B = nullptr, *C = nullptr;
  cudaMalloc(&A, M * K * sizeof(float));
  cudaMalloc(&B, K * N * sizeof(float));
  cudaMalloc(&C, M * N * sizeof(float));

  dim3 threads(16, 16);
  dim3 blocks((N + threads.x - 1) / threads.x, (M + threads.y - 1) / threads.y);
  matrixMulNaive<<<blocks, threads>>>(A, B, C, M, N, K);
  cudaDeviceSynchronize();

  cudaFree(A);
  cudaFree(B);
  cudaFree(C);
  return 0;
}
