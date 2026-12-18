#pragma once

#include <cstdint>
#include "EngineConfig.hpp"
#include "PerformanceMonitor.hpp"

namespace Gambit {

class Engine {
public:
    explicit Engine(const EngineConfig& config = EngineConfig{});

    bool initialize();
    void run();
    void update(float deltaTime);
    void shutdown();

    bool isRunning() const;
    const EngineConfig& getConfig() const;
    const PerformanceMonitor& getPerformanceMonitor() const;

private:
    EngineConfig config;
    PerformanceMonitor performanceMonitor;
    bool running = false;
    std::uint64_t frameCount = 0;
};

}
