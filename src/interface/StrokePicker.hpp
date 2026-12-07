#pragma once

#include <algorithm>
#include <cmath>

#include <Vector2.hpp>
#include <raylib.h>

#include "interface/Bouncer.hpp"

class StrokePicker {
  private:
    Bouncer vertical;
    Bouncer horizontal;
    Bouncer power = Bouncer(-1.0f); // -1 empty, 1 full
    float theta = 0.0f;             // radians, counter-clockwise from right
    bool spinning = true;

    float pointSpeed = 1.0f;
    float spinSpeed = PI;
    float powerSpeed = 1.0f;
    float fastSpeedMultiplier = 2.0f;
    float sizeIncrease = 4.0f;

    static float chord(float offset, float radius) {
        return std::sqrt(std::max(0.0f, radius * radius - offset * offset));
    }

    float speedBoost() const {
        int stopped = !vertical.isMoving() + !horizontal.isMoving() +
                      !spinning + !power.isMoving();
        return std::pow(fastSpeedMultiplier, stopped);
    }

    float pointRange() const {
        return std::max(0.0f, 1.0f - getPointRadius());
    }

  public:
    static constexpr float POINT_RADIUS = 0.06f; // ball radii

    void update(double dt) {
        float boost = speedBoost();
        power.update(dt, powerSpeed * boost, 1.0f);

        raylib::Vector2 point = getLockedPoint();
        vertical.update(dt, pointSpeed * boost, chord(point.x, pointRange()));
        horizontal.update(dt, pointSpeed * boost, chord(point.y, pointRange()));

        if (spinning) {
            theta = std::fmod(theta + spinSpeed * boost * dt, 2 * PI);
        }
    }

    void stopVertical() {
        vertical.stop();
    }

    void stopHorizontal() {
        horizontal.stop();
    }

    void stopSpin() {
        spinning = false;
    }

    void stopPower() {
        power.stop();
    }

    raylib::Vector2 getLockedPoint() const {
        raylib::Vector2 point = {
            horizontal.isMoving() ? 0.0f : horizontal.getValue(),
            vertical.isMoving() ? 0.0f : vertical.getValue()
        };
        float length = point.Length();
        if (length > pointRange()) {
            point = point * (pointRange() / length);
        }
        return point;
    }

    float getVertical() const {
        return vertical.isMoving() ? vertical.getValue() : getLockedPoint().y;
    }

    float getHorizontal() const {
        return horizontal.isMoving() ? horizontal.getValue()
                                     : getLockedPoint().x;
    }

    float getTheta() const {
        return theta;
    }

    float getFill() const {
        return (power.getValue() + 1.0f) / 2.0f;
    }

    float getSizeScale() const {
        return 1.0f + sizeIncrease * getFill();
    }

    float getPointRadius() const {
        return POINT_RADIUS * getSizeScale();
    }

    bool isVerticalLocked() const {
        return !vertical.isMoving();
    }

    bool isHorizontalLocked() const {
        return !horizontal.isMoving();
    }

    bool isSpinLocked() const {
        return !spinning;
    }

    bool isPowerLocked() const {
        return !power.isMoving();
    }

    bool done() const {
        return isVerticalLocked() && isHorizontalLocked() && isSpinLocked() &&
               isPowerLocked();
    }

    void reset() {
        vertical = Bouncer();
        horizontal = Bouncer();
        power = Bouncer(-1.0f);
        theta = 0.0f;
        spinning = true;
    }
};
