cmake_minimum_required(VERSION 3.20)

project(GAMBIT VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

add_library(gambit_engine
    Engine/C/Performance/frame_stats.c
    Engine/C/Networking/packet_codec.c
    Engine/Cpp/Core/EngineConfig.cpp
    Engine/Cpp/Core/Engine.cpp
    Engine/Cpp/Core/PerformanceMonitor.cpp
    Engine/Cpp/Gameplay/Player.cpp
    Engine/Cpp/Save/SaveSystem.cpp
    Engine/Cpp/Graphics/Renderer.cpp
)

target_include_directories(gambit_engine PUBLIC
    Engine/Cpp
)

target_link_libraries(gambit_engine PUBLIC SDL2::SDL2)

add_executable(gambit_desktop Desktop/main.cpp)
target_link_libraries(gambit_desktop PRIVATE gambit_engine)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(gambit_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()
