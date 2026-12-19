#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include <vector>

namespace Gambit {

class Renderer {
public:
    bool initialize(const char* title, int width, int height);
    void render();
    bool processEvents();
    void shutdown();

private:
    struct RenderModel {
        GLuint buffer = 0;
        GLsizei vertexCount = 0;
        float bounds[6] = {};
    };

    bool createProgram();
    bool loadModel(const char* path, RenderModel& model);
    void drawModel(const RenderModel& model, const float* modelMatrix);

    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;

    GLuint program = 0;

    GLint positionLocation = -1;
    GLint colorLocation = -1;
    GLint matrixLocation = -1;

    RenderModel world;
    RenderModel player;
    std::vector<RenderModel> npcs;

    bool running = false;

    float playerX = 0.0f;
    float playerZ = 0.0f;
    float playerScale = 1.0f;
    float worldCenterX = 0.0f;
    float worldCenterZ = 0.0f;
    float worldRadius = 15.0f;
    float worldFloor = 0.0f;

    // Third-person camera controls
    float cameraYaw = 0.785398f;
    float cameraPitch = 0.615f;
    float cameraDistance = 12.0f;
    bool cameraDragging = false;

    // Frame-rate-independent third-person movement
    float playerYaw = 0.0f;
    float playerY = 0.0f;
    float verticalVelocity = 0.0f;
    float gravity = 0.0f;
    float jumpVelocity = 0.0f;
    bool grounded = true;
    bool jumpRequested = false;
    Uint32 lastFrameTicks = 0;
};

}
