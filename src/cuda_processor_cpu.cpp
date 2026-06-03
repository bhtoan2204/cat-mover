#include "cuda_processor.h"

bool CudaProcessor::isAvailable() { return false; }

QImage CudaProcessor::processFrame(const QImage& input, int) { return input; }
