#include "Graphics/Renderer.hpp"

#include <iostream>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

static Gambit::Renderer renderer;

void gameLoop() {
    if (!renderer.processEvents()) {
        emscripten_cancel_main_loop();
        renderer.shutdown();
        return;
    }

    renderer.render();
}

int main() {
    if (!renderer.initialize("GAMBIT", 800, 600)) {
        std::cerr << "Could not initialize GAMBIT.\n";
        return 1;
    }

    emscripten_set_main_loop(gameLoop, 0, 1);
    return 0;
}

#else

int main() {
    Gambit::Renderer renderer;

    if (!renderer.initialize("GAMBIT", 800, 600)) {
        return 1;
    }

    while (renderer.processEvents()) {
        renderer.render();
        SDL_Delay(16);
    }

    renderer.shutdown();
    return 0;
}

#endif
