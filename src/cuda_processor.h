#pragma once
#include <QImage>

class CudaProcessor {
public:
    static bool   isAvailable();
    static QImage processFrame(const QImage& input, int frameIndex);
};
