#include "cuda_processor.h"
#include <cuda_runtime.h>

__global__ void rainbowGlow(uchar4* pixels, int width, int height, float phase) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    if (x >= width || y >= height) return;

    float nx   = (float)x / (float)width  - 0.5f;
    float ny   = (float)y / (float)height - 0.5f;
    float dist = sqrtf(nx * nx + ny * ny);
    float wave = 1.0f + 0.25f * sinf(phase - dist * 14.0f);

    int    idx = y * width + x;
    uchar4 p   = pixels[idx];
    pixels[idx] = make_uchar4(
        (unsigned char)min(255, (int)((float)p.x * wave)),
        (unsigned char)min(255, (int)((float)p.y * wave)),
        (unsigned char)min(255, (int)((float)p.z * wave)),
        p.w
    );
}

bool CudaProcessor::isAvailable() {
    int count = 0;
    return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
}

QImage CudaProcessor::processFrame(const QImage& input, int frameIndex) {
    if (input.isNull()) return input;

    QImage img = input.convertToFormat(QImage::Format_RGBA8888).copy();
    int    w   = img.width();
    int    h   = img.height();
    if (w <= 0 || h <= 0) return input;

    size_t sz  = (size_t)w * h * sizeof(uchar4);

    uchar4* d = nullptr;
    if (cudaMalloc(reinterpret_cast<void**>(&d), sz) != cudaSuccess) return input;

    if (cudaMemcpy(d, img.constBits(), sz, cudaMemcpyHostToDevice) != cudaSuccess) {
        cudaFree(d);
        return input;
    }

    dim3 block(16, 16);
    dim3 grid((w + 15) / 16, (h + 15) / 16);
    rainbowGlow<<<grid, block>>>(d, w, h, (float)frameIndex * 0.12f);
    if (cudaGetLastError() != cudaSuccess) {
        cudaFree(d);
        return input;
    }

    if (cudaMemcpy(img.bits(), d, sz, cudaMemcpyDeviceToHost) != cudaSuccess) {
        cudaFree(d);
        return input;
    }
    cudaFree(d);
    return img;
}
