#pragma once

#include <algorithm>

class Bouncer {
  private:
    float value;
    int direction;
    bool moving;

  public:
    Bouncer(float value = 0.0f) : value(value), direction(1), moving(true) {
    }

    void update(double dt, float speed, float limit) {
        if (!moving) {
            return;
        }

        value += direction * speed * dt;
        if (value > limit) {
            value = 2 * limit - value;
            direction = -1;
        } else if (value < -limit) {
            value = -2 * limit - value;
            direction = 1;
        }
        value = std::clamp(value, -limit, limit);
    }

    void stop() {
        moving = false;
    }

    bool isMoving() const {
        return moving;
    }

    float getValue() const {
        return value;
    }
};
