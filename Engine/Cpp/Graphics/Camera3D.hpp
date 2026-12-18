#pragma once
namespace Gambit {
struct Vec3 {
    float x = 0, y = 0, z = 0;
};
struct Camera3D {
    Vec3 position{0.0f, 2.0f, 5.0f};
    Vec3 target{0.0f, 0.0f, 0.0f};
    Vec3 up{0.0f, 1.0f, 0.0f};
    float fieldOfView = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
};
}
