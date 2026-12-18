import re
import shutil
import sys
from pathlib import Path

CPP = Path("Engine/Cpp/Graphics/Renderer.cpp")
HPP = Path("Engine/Cpp/Graphics/Renderer.hpp")

if not CPP.exists() or not HPP.exists():
    sys.exit("Run this from /workspaces/Gambit-v0.1")

cpp = CPP.read_text()
hpp = HPP.read_text()

if "uCamera" in cpp:
    sys.exit("Already patched.")

errors = []


def rep(text, old, new, label):
    if text.count(old) != 1:
        errors.append(f"{label}: expected 1 match, found {text.count(old)}")
        return text
    return text.replace(old, new, 1)


hpp = rep(
    hpp,
    "    float worldFloor = 0.0f;\n",
    "    float worldFloor = 0.0f;\n\n"
    "    float cameraZoom = 1.0f;\n"
    "    float cameraZoomTarget = 1.0f;\n",
    "header zoom members",
)

NEW_SHADERS = r'''const char* vertexShaderSource = R"GLSL(
attribute vec3 aPosition;
attribute vec3 aColor;
attribute vec3 aNormal;
uniform mat4 uMVP;
uniform mat4 uModel;
varying vec3 vColor;
varying vec3 vNormal;
varying vec3 vWorld;
void main() {
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorld = world.xyz;
    vNormal = (uModel * vec4(aNormal, 0.0)).xyz;
    vColor = aColor;
    gl_Position = uMVP * vec4(aPosition, 1.0);
}
)GLSL";

    const char* fragmentShaderSource = R"GLSL(
precision mediump float;
varying vec3 vColor;
varying vec3 vNormal;
varying vec3 vWorld;
uniform vec3 uCamera;
uniform float uFogDensity;
void main() {
    vec3 n = normalize(vNormal);
    vec3 toCamera = uCamera - vWorld;
    if (dot(n, toCamera) < 0.0) n = -n;

    vec3 sunDir = normalize(vec3(0.45, 0.85, 0.35));
    float diffuse = max(dot(n, sunDir), 0.0);
    float hemi = 0.5 + 0.5 * n.y;

    vec3 ambient = mix(vec3(0.30, 0.27, 0.30), vec3(0.50, 0.62, 0.80), hemi);
    vec3 sunLight = vec3(1.00,

cat >> patch-graphics.py <<'EOF'
LIT_BUILD = r'''    std::vector<float> lit;
    lit.reserve(vertices.size() * 9);

    for (std::size_t i = 0; i < vertices.size(); i += 3) {
        float n[3] = {0.0f, 1.0f, 0.0f};

        if (i + 2 < vertices.size()) {
            const Vertex& a = vertices[i];
            const Vertex& b = vertices[i + 1];
            const Vertex& c = vertices[i + 2];

            float e1[3] = {b.x - a.x, b.y - a.y, b.z - a.z};
            float e2[3] = {c.x - a.x, c.y - a.y, c.z - a.z};

            cross3(e1, e2, n);
            normalize3(n);

            if (n[0]*n[0] + n[1]*n[1] + n[2]*n[2] < 0.5f) {
                n[0] = 0.0f; n[1] = 1.0f; n[2] = 0.0f;
            }
        }

        for (std::size_t k = i; k < i + 3 && k < vertices.size(); ++k) {
            const Vertex& v = vertices[k];
            lit.insert(lit.end(), {v.x, v.y, v.z, v.r, v.g, v.b, n[0], n[1], n[2]});
        }
    }

    glGenBuffers(1, &model.buffer);
'''
cpp = rep(cpp, "    glGenBuffers(1, &model.buffer);\n", LIT_BUILD, "build lit vertices")

cpp = rep(
    cpp,
    "static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),\n        vertices.data(),",
    "static_cast<GLsizeiptr>(lit.size() * sizeof(float)),\n        lit.data(),",
    "upload lit vertices",
)

cpp = rep(
    cpp,
    "sizeof(Vertex), reinterpret_cast<void*>(0)",
    "sizeof(float) * 9, reinterpret_cast<void*>(0)",
    "position stride",
)
cpp = rep(
    cpp,
    "sizeof(Vertex), reinterpret_cast<void*>(sizeof(float) * 3)",
    "sizeof(float) * 9, reinterpret_cast<void*>(sizeof(float) * 3)\n"
    "    );\n\n"
    "    glEnableVertexAttribArray(2);\n"
    "    glVertexAttribPointer(\n"
    "        2, 3, GL_FLOAT, GL_FALSE,\n"
    "        sizeof(float) * 9, reinterpret_cast<void*>(sizeof(float) * 6)",
    "colour stride + normal attribute",
)

cpp = rep(
    cpp,
    "    lookAt(view, eye, target);\n",
    "    float zoomedEye[3] = {\n"
    "        target[0] + (eye[0] - target[0]) * cameraZoom,\n"
    "        target[1] + (eye[1] - target[1]) * cameraZoom,\n"
    "        target[2] + (eye[2] - target[2]) * cameraZoom\n"
    "    };\n\n"
    "    lookAt(view, zoomedEye, target);\n",
    "zoomed camera",
)

cpp = rep(
    cpp,
    "    glUniformMatrix4fv(matrixLocation, 1, GL_FALSE, mvp);\n",
    "    glUniformMatrix4fv(matrixLocation, 1, GL_FALSE, mvp);\n"
    '    glUniformMatrix4fv(glGetUniformLocation(program, "uModel"), 1, GL_FALSE, modelMatrix);\n'
    '    glUniform3f(glGetUniformLocation(program, "uCamera"), zoomedEye[0], zoomedEye[1], zoomedEye[2]);\n'
    '    glUniform1f(glGetUniformLocation(program, "uFogDensity"), 0.12f / std::max(worldRadius, 0.001f));\n',
    "lighting uniforms",
)

cpp = rep(
    cpp,
    "    const Uint8* keys = SDL_GetKeyboardState(nullptr);\n",
    "    const Uint8* keys = SDL_GetKeyboardState(nullptr);\n\n"
    "    // Zoom: Q / + zoom in, E / - zoom out (mouse wheel handled in processEvents)\n"
    "    if (keys[SDL_SCANCODE_Q] || keys[SDL_SCANCODE_EQUALS] || keys[SDL_SCANCODE_KP_PLUS]) {\n"
    "        cameraZoomTarget *= 0.98f;\n"
    "    }\n"
    "    if (keys[SDL_SCANCODE_E] || keys[SDL_SCANCODE_MINUS] || keys[SDL_SCANCODE_KP_MINUS]) {\n"
    "        cameraZoomTarget *= 1.02f;\n"
    "    }\n"
    "    cameraZoomTarget = std::max(0.15f, std::min(cameraZoomTarget, 3.0f));\n"
    "    cameraZoom += (cameraZoomTarget - cameraZoom) * 0.15f;\n",
    "keyboard zoom",
)

cpp = rep(
    cpp,
    "    while (SDL_PollEvent(&event)) {\n",
    "    while (SDL_PollEvent(&event)) {\n"
    "        if (event.type == SDL_MOUSEWHEEL) {\n"
    "            cameraZoomTarget *= std::pow(0.88f, static_cast<float>(event.wheel.y));\n"
    "            cameraZoomTarget = std::max(0.15f, std::min(cameraZoomTarget, 3.0f));\n"
    "        }\n\n",
    "mouse wheel zoom",
)

cpp = rep(
    cpp,
    "    glClearColor(0.035f, 0.055f, 0.09f, 1.0f);\n",
    "    glEnable(GL_DEPTH_TEST);\n"
    "    glClearColor(0.62f, 0.74f, 0.88f, 1.0f);\n",
    "sky colour",
)

cpp = rep(
    cpp,
    "    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);\n",
    "    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);\n"
    "    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);\n"
    "    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);\n",
    "anti-aliasing",
)

if errors:
    print("NOTHING WAS CHANGED. These anchors did not match:")
    for e in errors:
        print("  -", e)
    print("Send this output to Claude.")
    sys.exit(1)

for path in (CPP, HPP):
    backup = path.with_name(path.name + ".bak-graphics")
    if not backup.exists():
        shutil.copy2(path, backup)

CPP.write_text(cpp)
HPP.write_text(hpp)
print("Patched Renderer.cpp and Renderer.hpp.")
