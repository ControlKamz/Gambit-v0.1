#include "Graphics/Renderer.hpp"

#include <iostream>

int main() {
    Gambit::Renderer renderer;

    if (!renderer.initialize("GAMBIT", 800, 600)) {
        std::cerr << "Could not start GAMBIT graphics.\n";
        return 1;
    }

    while (renderer.processEvents()) {
        renderer.render();
        SDL_Delay(16);
    }

    renderer.shutdown();

    return 0;
}
