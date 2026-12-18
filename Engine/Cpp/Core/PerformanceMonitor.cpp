#include "PerformanceMonitor.hpp"

namespace Gambit {

void PerformanceMonitor::update(float deltaTime) {
    if (deltaTime <= 0.0f) {
        return;
    }

    frameTimeMs = deltaTime * 1000.0f;
    accumulatedTime += deltaTime;
    ++totalFrames;
    ++sampleFrames;

    if (accumulatedTime >= 1.0f) {
        fps = static_cast<float>(sampleFrames) / accumulatedTime;
        accumulatedTime = 0.0f;
        sampleFrames = 0;
    }
}

float PerformanceMonitor::getFPS() const {
    return fps;
}

float PerformanceMonitor::getFrameTimeMs() const {
    return frameTimeMs;
}

std::uint64_t PerformanceMonitor::getTotalFrames() const {
    return totalFrames;
}

void PerformanceMonitor::reset() {
    fps = 0.0f;
    frameTimeMs = 0.0f;
    accumulatedTime = 0.0f;
    totalFrames = 0;
    sampleFrames = 0;
}

}
