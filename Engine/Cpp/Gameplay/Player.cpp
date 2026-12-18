#include "Gameplay/Player.hpp"

namespace Gambit {

void Player::move(const Vector3& direction, float speed, float deltaTime) {
    if (speed < 0.0F || deltaTime <= 0.0F) {
        return;
    }

    position.x += direction.x * speed * deltaTime;
    position.y += direction.y * speed * deltaTime;
    position.z += direction.z * speed * deltaTime;
}

const Vector3& Player::getPosition() const {
    return position;
}

}
