#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>

namespace Gambit {

class Renderer {
public:
    bool initialize(const char* title, int width, int height);
    void render();
    bool processEvents();
    void shutdown();

private:
    bool createProgram();

    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
    GLuint program = 0;
    GLuint vertexBuffer = 0;
    GLint positionLocation = -1;
    GLint colorLocation = -1;
    GLint matrixLocation = -1;
    bool running = false;
    float angle = 0.0f;
};

}
