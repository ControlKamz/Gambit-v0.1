#include "Graphics/Renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace Gambit {

namespace {

struct Vertex {
    float x, y, z;
    float r, g, b;
};

float dot3(const float* a, const float* b) {
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}

void cross3(const float* a, const float* b, float* out) {
    out[0] = a[1]*b[2] - a[2]*b[1];
    out[1] = a[2]*b[0] - a[0]*b[2];
    out[2] = a[0]*b[1] - a[1]*b[0];
}

void normalize3(float* v) {
    float length = std::sqrt(dot3(v, v));
    if (length > 0.00001f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

void identity(float* m) {
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void multiply(const float* a, const float* b, float* out) {
    float result[16] = {};

    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            for (int k = 0; k < 4; ++k) {
                result[c*4+r] += a[k*4+r] * b[c*4+k];
            }
        }
    }

    for (int i = 0; i < 16; ++i) out[i] = result[i];
}

void perspective(float* m, float fov, float aspect, float nearPlane, float farPlane) {
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;

    float f = 1.0f / std::tan(fov * 0.5f);

    m[0] = f / aspect;
    m[5] = f;
    m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
    m[11] = -1.0f;
    m[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
}

void lookAt(float* m, const float* eye, const float* target) {
    float forward[3] = {
        target[0] - eye[0],
        target[1] - eye[1],
        target[2] - eye[2]
    };

    normalize3(forward);

    float up[3] = {0.0f, 1.0f, 0.0f};
    float side[3];
    cross3(forward, up, side);
    normalize3(side);

    float correctedUp[3];
    cross3(side, forward, correctedUp);

    identity(m);

    m[0] = side[0];
    m[1] = correctedUp[0];
    m[2] = -forward[0];

    m[4] = side[1];
    m[5] = correctedUp[1];
    m[6] = -forward[1];

    m[8] = side[2];
    m[9] = correctedUp[2];
    m[10] = -forward[2];

    m[12] = -dot3(side, eye);
    m[13] = -dot3(correctedUp, eye);
    m[14] = dot3(forward, eye);
}

void translation(float* m, float x, float y, float z) {
    identity(m);
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

void scaleMatrix(float* m, float scale) {
    identity(m);
    m[0] = scale;
    m[5] = scale;
    m[10] = scale;
}

void rotationY(float* m, float angle) {
    identity(m);
    float c = std::cos(angle);
    float s = std::sin(angle);

    m[0] = c;
    m[2] = -s;
    m[8] = s;
    m[10] = c;
}

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        char log[2048] = {};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader compilation failed: " << log << '\n';
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

}

bool Renderer::createProgram() {
    const char* vertexShaderSource =
        "attribute vec3 aPosition;\n"
        "attribute vec3 aColor;\n"
        "uniform mat4 uMVP;\n"
        "varying vec3 vColor;\n"
        "void main() {\n"
        "    gl_Position = uMVP * vec4(aPosition, 1.0);\n"
        "    vColor = aColor;\n"
        "}\n";

    const char* fragmentShaderSource =
        "precision mediump float;\n"
        "varying vec3 vColor;\n"
        "void main() {\n"
        "    gl_FragColor = vec4(vColor, 1.0);\n"
        "}\n";

    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    if (!vertexShader || !fragmentShader) return false;

    program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aColor");
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char log[2048] = {};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "Shader linking failed: " << log << '\n';
        return false;
    }

    positionLocation = glGetAttribLocation(program, "aPosition");
    colorLocation = glGetAttribLocation(program, "aColor");
    matrixLocation = glGetUniformLocation(program, "uMVP");

    return true;
}

bool Renderer::loadModel(const char* path, RenderModel& model) {
    std::string pathString(path);
    std::string fileName = pathString.substr(
        pathString.find_last_of('/') == std::string::npos
            ? 0
            : pathString.find_last_of('/') + 1
    );

    std::string candidates[2] = {
        pathString,
        std::string("/Assets/Models/") + fileName
    };

    std::ifstream file;
    std::string selected;

    for (const auto& candidate : candidates) {
        file.open(candidate, std::ios::binary);
        if (file) {
            selected = candidate;
            break;
        }
        file.clear();
    }

    if (!file) {
        std::cerr << "Could not open model: " << path << '\n';
        return false;
    }

    char magic[4] = {};
    std::uint32_t version = 0;
    std::uint32_t count = 0;

    file.read(magic, 4);
    file.read(reinterpret_cast<char*>(&version), sizeof(version));
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    file.read(reinterpret_cast<char*>(model.bounds), sizeof(model.bounds));

    if (!file || std::string(magic, 4) != "GMBT" || version != 1 || count == 0) {
        std::cerr << "Invalid GAMBIT model file: " << selected << '\n';
        return false;
    }

    if (count > 10000000) {
        std::cerr << "Model is too large: " << selected << '\n';
        return false;
    }

    std::vector<Vertex> vertices(count);
    file.read(
        reinterpret_cast<char*>(vertices.data()),
        static_cast<std::streamsize>(vertices.size() * sizeof(Vertex))
    );

    if (!file) {
        std::cerr << "Model data is incomplete: " << selected << '\n';
        return false;
    }

    glGenBuffers(1, &model.buffer);
    glBindBuffer(GL_ARRAY_BUFFER, model.buffer);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
        vertices.data(),
        GL_STATIC_DRAW
    );

    model.vertexCount = static_cast<GLsizei>(vertices.size());

    std::cout << "Loaded " << selected
              << " (" << model.vertexCount << " vertices)\n";

    return true;
}

bool Renderer::initialize(const char* title, int width, int height) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        return false;
    }

    context = SDL_GL_CreateContext(window);

    if (!context) {
        std::cerr << "OpenGL context failed: " << SDL_GetError() << '\n';
        return false;
    }

#ifndef __EMSCRIPTEN__
    SDL_GL_SetSwapInterval(1);
#endif

    if (!createProgram()) return false;

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);

    if (!loadModel("Assets/Models/map.gmesh", world)) {
        std::cerr << "World map failed to load.\n";
        return false;
    }

    if (!loadModel("Assets/Models/player.gmesh", player)) {
        std::cerr << "Player model failed to load.\n";
        return false;
    }

    worldCenterX = (world.bounds[0] + world.bounds[3]) * 0.5f;
    worldCenterZ = (world.bounds[2] + world.bounds[5]) * 0.5f;
    worldFloor = world.bounds[1];

    float worldWidth = world.bounds[3] - world.bounds[0];
    float worldDepth = world.bounds[5] - world.bounds[2];

    worldRadius = std::max(worldWidth, worldDepth) * 0.5f;
    worldRadius = std::max(worldRadius, 8.0f);

    float playerHeight = player.bounds[4] - player.bounds[1];
    if (playerHeight < 0.001f) playerHeight = 1.0f;

    playerScale = (worldRadius * 0.035f) / playerHeight;
    playerScale = std::max(0.01f, std::min(playerScale, 10.0f));

    playerX = worldCenterX;
    playerZ = worldCenterZ;
    playerY = 0.0f;
    verticalVelocity = 0.0f;
    grounded = true;
    gravity = worldRadius * 1.8f;
    jumpVelocity = worldRadius * 0.75f;
    lastFrameTicks = SDL_GetTicks();

    const char* npcFiles[] = {
        "Royal_Guard.gmesh",
        "Royal_Councillor.gmesh",
        "Royal_Messenger.gmesh",
        "Scholar_Oren.gmesh",
        "Village_Elder.gmesh",
        "Village_Merchant.gmesh",
        "Blacksmith.gmesh",
        "Healer.gmesh",
        "Royal_Knight.gmesh",
        "Forest_Ranger.gmesh",
        "Travelling_Merchant.gmesh",
        "Tavern_Keeper.gmesh",
        "Frontier_Captain.gmesh",
        "Ruins_Guardian.gmesh",
        "Bandit_Leader.gmesh",
        "Noble_Lady.gmesh"
    };

    for (const char* name : npcFiles) {
        std::string path = std::string("Assets/Models/converted/") + name;
        RenderModel npc;

        if (loadModel(path.c_str(), npc)) {
            npcs.push_back(npc);
        }
    }

    running = true;

    std::cout << "\nGAMBIT renderer initialized.\n"
              << "NPC models loaded: " << npcs.size() << '\n'
              << "Controls: WASD or arrow keys to move; ESC to exit.\n";

    return true;
}

void Renderer::drawModel(const RenderModel& model, const float* modelMatrix) {
    if (!model.buffer || model.vertexCount <= 0) return;

    cameraDistance = std::max(
        worldRadius * 0.25f,
        std::min(cameraDistance, worldRadius * 4.0f)
    );

    float horizontalDistance = cameraDistance * std::cos(cameraPitch);

    float eye[3] = {
        playerX + horizontalDistance * std::sin(cameraYaw),
        worldFloor + worldRadius * 0.08f +
            cameraDistance * std::sin(cameraPitch),
        playerZ + horizontalDistance * std::cos(cameraYaw)
    };

    float target[3] = {
        playerX,
        worldFloor + worldRadius * 0.08f + playerY,
        playerZ
    };

    int width = 1;
    int height = 1;
    SDL_GL_GetDrawableSize(window, &width, &height);

    float projection[16];
    float view[16];
    float viewProjection[16];
    float mvp[16];

    perspective(
        projection,
        0.90f,
        static_cast<float>(width) / static_cast<float>(std::max(height, 1)),
        0.1f,
        worldRadius * 15.0f + 100.0f
    );

    lookAt(view, eye, target);
    multiply(projection, view, viewProjection);
    multiply(viewProjection, modelMatrix, mvp);

    glUniformMatrix4fv(matrixLocation, 1, GL_FALSE, mvp);

    glBindBuffer(GL_ARRAY_BUFFER, model.buffer);

    glEnableVertexAttribArray(positionLocation);
    glEnableVertexAttribArray(colorLocation);

    glVertexAttribPointer(
        positionLocation, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), reinterpret_cast<void*>(0)
    );

    glVertexAttribPointer(
        colorLocation, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), reinterpret_cast<void*>(sizeof(float) * 3)
    );

    glDrawArrays(GL_TRIANGLES, 0, model.vertexCount);
}

void Renderer::render() {
    if (!window || !program) return;

    // Calculate elapsed time and prevent large movement after pauses.
    Uint32 now = SDL_GetTicks();
    float deltaTime = lastFrameTicks == 0
        ? 1.0f / 60.0f
        : static_cast<float>(now - lastFrameTicks) / 1000.0f;
    lastFrameTicks = now;
    deltaTime = std::max(0.0f, std::min(deltaTime, 0.05f));

    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    // Camera-relative movement.
    float forwardInput = 0.0f;
    float rightInput = 0.0f;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])
        forwardInput += 1.0f;
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])
        forwardInput -= 1.0f;
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
        rightInput += 1.0f;
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
        rightInput -= 1.0f;

    float inputLength = std::sqrt(
        forwardInput * forwardInput + rightInput * rightInput
    );

    if (inputLength > 1.0f) {
        forwardInput /= inputLength;
        rightInput /= inputLength;
    }

    float sinYaw = std::sin(cameraYaw);
    float cosYaw = std::cos(cameraYaw);

    float moveX = -sinYaw * forwardInput + cosYaw * rightInput;
    float moveZ = -cosYaw * forwardInput - sinYaw * rightInput;

    const bool sprinting = keys[SDL_SCANCODE_LSHIFT] ||
                           keys[SDL_SCANCODE_RSHIFT];

    float movementSpeed = worldRadius * 0.24f;
    if (sprinting) movementSpeed *= 1.65f;

    playerX += moveX * movementSpeed * deltaTime;
    playerZ += moveZ * movementSpeed * deltaTime;

    // Face the direction of travel.
    if (inputLength > 0.001f) {
        float targetYaw = std::atan2(moveX, moveZ);
        float difference = targetYaw - playerYaw;

        while (difference > 3.14159265f) difference -= 6.2831853f;
        while (difference < -3.14159265f) difference += 6.2831853f;

        float turnAmount = std::min(1.0f, deltaTime * 12.0f);
        playerYaw += difference * turnAmount;
    }

    // Jump and gravity.
    if (jumpRequested && grounded) {
        verticalVelocity = jumpVelocity;
        grounded = false;
    }
    jumpRequested = false;

    if (!grounded) {
        verticalVelocity -= gravity * deltaTime;
        playerY += verticalVelocity * deltaTime;

        if (playerY <= 0.0f) {
            playerY = 0.0f;
            verticalVelocity = 0.0f;
            grounded = true;
        }
    }

    // Keep the character inside the generated world.
    playerX = std::max(
        world.bounds[0] - worldRadius * 0.05f,
        std::min(playerX, world.bounds[3] + worldRadius * 0.05f)
    );

    playerZ = std::max(
        world.bounds[2] - worldRadius * 0.05f,
        std::min(playerZ, world.bounds[5] + worldRadius * 0.05f)
    );

    int width = 1;
    int height = 1;
    SDL_GL_GetDrawableSize(window, &width, &height);

    glViewport(0, 0, width, height);
    glClearColor(0.035f, 0.055f, 0.09f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(program);

    float modelMatrix[16];
    identity(modelMatrix);
    drawModel(world, modelMatrix);

    float translationMatrix[16];
    float scale[16];
    float rotation[16];
    float temporary[16];

    translation(
        translationMatrix,
        playerX,
        worldFloor + playerY - player.bounds[1] * playerScale,
        playerZ
    );

    scaleMatrix(scale, playerScale);
    rotationY(rotation, playerYaw);

    multiply(translationMatrix, rotation, temporary);
    multiply(temporary, scale, modelMatrix);

    drawModel(player, modelMatrix);

    for (std::size_t i = 0; i < npcs.size(); ++i) {
        float angle = static_cast<float>(i) * 6.2831853f /
                      static_cast<float>(std::max<std::size_t>(npcs.size(), 1));

        float distance = worldRadius * 0.18f;

        float x = worldCenterX + std::cos(angle) * distance;
        float z = worldCenterZ + std::sin(angle) * distance;

        float npcHeight = npcs[i].bounds[4] - npcs[i].bounds[1];
        if (npcHeight < 0.001f) npcHeight = 1.0f;

        float npcScale = (worldRadius * 0.030f) / npcHeight;
        npcScale = std::max(0.01f, std::min(npcScale, 10.0f));

        translation(
            translationMatrix,
            x,
            worldFloor - npcs[i].bounds[1] * npcScale,
            z
        );

        scaleMatrix(scale, npcScale);
        multiply(translationMatrix, scale, modelMatrix);

        drawModel(npcs[i], modelMatrix);
    }

    SDL_GL_SwapWindow(window);
}

bool Renderer::processEvents() {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        }

        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE:
                    running = false;
                    break;
                case SDLK_SPACE:
                    if (grounded) jumpRequested = true;
                    break;
                case SDLK_q:
                    cameraYaw -= 0.08f;
                    break;
                case SDLK_e:
                    cameraYaw += 0.08f;
                    break;
                case SDLK_UP:
                    cameraPitch = std::min(cameraPitch + 0.06f, 1.35f);
                    break;
                case SDLK_DOWN:
                    cameraPitch = std::max(cameraPitch - 0.06f, 0.12f);
                    break;
                default:
                    break;
            }
        }

        if (event.type == SDL_MOUSEBUTTONDOWN &&
            event.button.button == SDL_BUTTON_RIGHT) {
            cameraDragging = true;
        }

        if (event.type == SDL_MOUSEBUTTONUP &&
            event.button.button == SDL_BUTTON_RIGHT) {
            cameraDragging = false;
        }

        if (event.type == SDL_MOUSEMOTION && cameraDragging) {
            cameraYaw -= static_cast<float>(event.motion.xrel) * 0.006f;
            cameraPitch += static_cast<float>(event.motion.yrel) * 0.006f;
            cameraPitch = std::max(0.12f, std::min(cameraPitch, 1.35f));
        }

        if (event.type == SDL_MOUSEWHEEL) {
            float direction = static_cast<float>(event.wheel.y);
            if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
                direction = -direction;
            }

            cameraDistance -= direction * worldRadius * 0.08f;
            cameraDistance = std::max(
                worldRadius * 0.25f,
                std::min(cameraDistance, worldRadius * 4.0f)
            );
        }
    }

    return running;
}

void Renderer::shutdown() {
    if (world.buffer) glDeleteBuffers(1, &world.buffer);
    if (player.buffer) glDeleteBuffers(1, &player.buffer);

    for (auto& npc : npcs) {
        if (npc.buffer) glDeleteBuffers(1, &npc.buffer);
    }

    npcs.clear();

    if (program) {
        glDeleteProgram(program);
        program = 0;
    }

    if (context) {
        SDL_GL_DeleteContext(context);
        context = nullptr;
    }

    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_Quit();
}

}
