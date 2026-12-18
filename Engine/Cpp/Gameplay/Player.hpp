#pragma once

namespace Gambit {

struct Vector3 {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
};

class Player {
public:
    void move(const Vector3& direction, float speed, float deltaTime);
    const Vector3& getPosition() const;

private:
    Vector3 position;
};

}
