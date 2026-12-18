#pragma once

#include <cstdint>

namespace Gambit {

class PerformanceMonitor {
public:
    void update(float deltaTime);

    float getFPS() const;
    float getFrameTimeMs() const;
    std::uint64_t getTotalFrames() const;

    void reset();

private:
    float fps = 0.0f;
    float frameTimeMs = 0.0f;
    float accumulatedTime = 0.0f;

    std::uint64_t totalFrames = 0;
    std::uint32_t sampleFrames = 0;
};

}
