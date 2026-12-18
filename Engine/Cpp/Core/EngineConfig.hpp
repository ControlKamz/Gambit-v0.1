#pragma once

#include <cstdint>

namespace Gambit {

struct EngineConfig {
    const char* gameTitle = "GAMBIT";

    std::uint32_t windowWidth = 1280;
    std::uint32_t windowHeight = 720;

    std::uint32_t targetFPS = 60;

    bool enableVSync = true;
    bool enableAudio = true;
    bool enableNetworking = true;

    bool isBrowserBuild = false;
    bool isMultiplayerEnabled = true;
};

}