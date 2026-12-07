#pragma once

#include <algorithm>
#include <cmath>

#include "Camera3D.hpp"
#include "Vector3.hpp"
#include "game/Stroke.hpp"
#include <raylib.h>

#include "forces/ForceResult.hpp"
#include "structures/Mat3.hpp"
#include "structures/State.hpp"

class StrokeForce {
  private:
    Stroke &stroke;

  public:
    StrokeForce(Stroke &stroke) : stroke(stroke) {
    }

    ForceResult at(const State &s, const raylib::Camera3D &camera, float h)
        const {
        if (!stroke.ready) {
            return NO_FORCE_RESULT;
        }

        raylib::Vector3 target =
            (raylib::Vector3(camera.GetTarget()) -
             raylib::Vector3(camera.GetPosition()));
        target = raylib::Vector3(target.x, 0, target.z).Normalize();
        float angle = 90 * DEG2RAD - stroke.angle;
        float cs = std::cos(angle);
        float sn = std::sin(angle);
        Mat3 rot = Mat3(cs, 0, -sn, 0, 1, 0, sn, 0, cs);
        raylib::Vector3 forward = rot * target;
        raylib::Vector3 up(0, 1, 0);

        float x = stroke.horizontal;
        float y = stroke.vertical;
        float depth = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y));
        raylib::Vector3 right = forward.CrossProduct(up);
        raylib::Vector3 r = (right * x + up * y - forward * depth) * s.scale;
        float hitStrength = 0;
        float liftStrength = 0;
        float spinStrength = 0;

        switch (stroke.club) {
        case Stroke::DRIVER:
            hitStrength = 50;
            liftStrength = 0.2f;
            spinStrength = 10;
            break;
        case Stroke::IRON:
            hitStrength = 40;
            liftStrength = 0.6;
            spinStrength = 15;
            break;
        case Stroke::WEDGE:
            hitStrength = 30;
            liftStrength = 1.2;
            spinStrength = 20;
            break;
        case Stroke::PUTTER:
            hitStrength = 40;
            liftStrength = 0;
            spinStrength = 5;
            break;
        case Stroke::NONE:
            break;
        }

        ForceResult result = {
            (forward + (up * liftStrength)) * hitStrength * stroke.strength *
                s.mass / h,
            r.CrossProduct(forward) * spinStrength * stroke.strength / h,
        };

        stroke.reset();
        return result;
    }
};