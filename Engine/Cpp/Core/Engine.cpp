#include "Engine.hpp"

#include <chrono>
#include <thread>

namespace Gambit {

Engine::Engine(const EngineConfig& engineConfig)
    : config(engineConfig) {
}

bool Engine::initialize() {
    if (config.targetFPS == 0) {
        return false;
    }

    running = true;
    frameCount = 0;
    performanceMonitor.reset();
    return true;
}

void Engine::run() {
    using Clock = std::chrono::steady_clock;

    const auto frameDuration =
        std::chrono::duration<double>(1.0 / config.targetFPS);

    auto previousFrame = Clock::now();

    while (running) {
        const auto frameStart = Clock::now();

        const float deltaTime =
            std::chrono::duration<float>(
                frameStart - previousFrame
            ).count();

        previousFrame = frameStart;

        update(deltaTime);
        ++frameCount;

        std::this_thread::sleep_until(
            frameStart +
            std::chrono::duration_cast<Clock::duration>(frameDuration)
        );
    }
}

void Engine::update(float deltaTime) {
    performanceMonitor.update(deltaTime);
}

void Engine::shutdown() {
    running = false;
}

bool Engine::isRunning() const {
    return running;
}

const EngineConfig& Engine::getConfig() const {
    return config;
}

const PerformanceMonitor& Engine::getPerformanceMonitor() const {
    return performanceMonitor;
}

}
