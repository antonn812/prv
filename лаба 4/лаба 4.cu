#include <iostream>
#include <vector>
#include <chrono>
#include <cmath>
#include <cuda_runtime.h>
#include <device_launch_parameters.h>

// --- Task 1: Array Exponentiation ---

void powerArrayCPU(const float* A, float* B, int N, float p) {
    for (int i = 0; i < N; ++i) {
        B[i] = powf(A[i], p);
    }
}

__global__ void powerArrayCUDA(const float* A, float* B, int N, float p) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < N) {
        B[idx] = powf(A[idx], p);
    }
}

// --- Task 2: Image Rotation ---

void rotateImageCPU(const unsigned char* input, unsigned char* output, int width, int height) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            output[y * width + x] = input[(height - x - 1) * width + y];
        }
    }
}

__global__ void rotateImageCUDA(unsigned char* input, unsigned char* output, int width, int height) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;

    if (x < width && y < height) {
        output[y * width + x] = input[(height - x - 1) * width + y];
    }
}

void checkCudaError(cudaError_t err, const char* msg) {
    if (err != cudaSuccess) {
        std::cerr << "CUDA Error (" << msg << "): " << cudaGetErrorString(err) << std::endl;
        exit(EXIT_FAILURE);
    }
}

int main() {
    // --- Task 1 Execution ---
    std::cout << "--- Task 1: Array Exponentiation ---" << std::endl;
    const int N1 = 500000;
    const float p = 0.5f;
    size_t size1 = N1 * sizeof(float);

    std::vector<float> h_A1(N1), h_B1_CPU(N1), h_B1_GPU(N1);
    for (int i = 0; i < N1; ++i) h_A1[i] = static_cast<float>(i + 1);

    // CPU Task 1
    auto start = std::chrono::high_resolution_clock::now();
    powerArrayCPU(h_A1.data(), h_B1_CPU.data(), N1, p);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> cpu_duration1 = end - start;
    std::cout << "CPU Time: " << cpu_duration1.count() << " ms" << std::endl;

    // GPU Task 1
    float *d_A1, *d_B1;
    checkCudaError(cudaMalloc(&d_A1, size1), "Malloc d_A1");
    checkCudaError(cudaMalloc(&d_B1, size1), "Malloc d_B1");

    checkCudaError(cudaMemcpy(d_A1, h_A1.data(), size1, cudaMemcpyHostToDevice), "Copy to d_A1");

    int threadsPerBlock1 = 256;
    int blocksPerGrid1 = (N1 + threadsPerBlock1 - 1) / threadsPerBlock1;

    start = std::chrono::high_resolution_clock::now();
    powerArrayCUDA<<<blocksPerGrid1, threadsPerBlock1>>>(d_A1, d_B1, N1, p);
    checkCudaError(cudaDeviceSynchronize(), "Kernel 1 execution");
    end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> gpu_duration1 = end - start;
    std::cout << "GPU Time: " << gpu_duration1.count() << " ms" << std::endl;

    checkCudaError(cudaMemcpy(h_B1_GPU.data(), d_B1, size1, cudaMemcpyDeviceToHost), "Copy from d_B1");

    // Verification Task 1
    bool success1 = true;
    for (int i = 0; i < 10; ++i) { // Check first 10
        if (std::abs(h_B1_CPU[i] - h_B1_GPU[i]) > 1e-5) success1 = false;
    }
    std::cout << "Task 1 Verification: " << (success1 ? "Success" : "Failure") << std::endl;

    cudaFree(d_A1);
    cudaFree(d_B1);

    // --- Task 2 Execution ---
    std::cout << "\n--- Task 2: Image Rotation (90 deg CW) ---" << std::endl;
    const int width = 512;
    const int height = 512;
    const int N2 = width * height;
    size_t size2 = N2 * sizeof(unsigned char);

    std::vector<unsigned char> h_input2(N2), h_output2_CPU(N2), h_output2_GPU(N2);
    for (int i = 0; i < N2; ++i) h_input2[i] = static_cast<unsigned char>(i % 256);

    // CPU Task 2
    start = std::chrono::high_resolution_clock::now();
    rotateImageCPU(h_input2.data(), h_output2_CPU.data(), width, height);
    end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> cpu_duration2 = end - start;
    std::cout << "CPU Time: " << cpu_duration2.count() << " ms" << std::endl;

    // GPU Task 2
    unsigned char *d_input2, *d_output2;
    checkCudaError(cudaMalloc(&d_input2, size2), "Malloc d_input2");
    checkCudaError(cudaMalloc(&d_output2, size2), "Malloc d_output2");

    checkCudaError(cudaMemcpy(d_input2, h_input2.data(), size2, cudaMemcpyHostToDevice), "Copy to d_input2");

    dim3 threadsPerBlock2(16, 16);
    dim3 blocksPerGrid2((width + threadsPerBlock2.x - 1) / threadsPerBlock2.x,
                        (height + threadsPerBlock2.y - 1) / threadsPerBlock2.y);

    start = std::chrono::high_resolution_clock::now();
    rotateImageCUDA<<<blocksPerGrid2, threadsPerBlock2>>>(d_input2, d_output2, width, height);
    checkCudaError(cudaDeviceSynchronize(), "Kernel 2 execution");
    end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> gpu_duration2 = end - start;
    std::cout << "GPU Time: " << gpu_duration2.count() << " ms" << std::endl;

    checkCudaError(cudaMemcpy(h_output2_GPU.data(), d_output2, size2, cudaMemcpyDeviceToHost), "Copy from d_output2");

    // Verification Task 2
    bool success2 = true;
    for (int i = 0; i < N2; ++i) {
        if (h_output2_CPU[i] != h_output2_GPU[i]) {
            success2 = false;
            break;
        }
    }
    std::cout << "Task 2 Verification: " << (success2 ? "Success" : "Failure") << std::endl;

    cudaFree(d_input2);
    cudaFree(d_output2);

    return 0;
}
