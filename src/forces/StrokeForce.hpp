#pragma once

#include <algorithm>
#include <cmath>

#include "Vector3.hpp"
#include "game/Stroke.hpp"
#include <raylib.h>

#include "forces/ForceResult.hpp"
#include "structures/State.hpp"

class StrokeForce {
  private:
    Stroke &stroke;

  public:
    StrokeForce(Stroke &stroke) : stroke(stroke) {
    }

    ForceResult at(const State &s, float h) const {
        if (!stroke.ready) {
            return NO_FORCE_RESULT;
        }

        raylib::Vector3 forward(
            std::cos(stroke.angle), 0, std::sin(stroke.angle)
        );
        raylib::Vector3 up(0, 1, 0);

        float x = stroke.horizontal;
        float y = stroke.vertical;
        float depth = std::sqrt(std::max(0.0f, 1.0f - x * x - y * y));
        raylib::Vector3 right = forward.CrossProduct(up);
        raylib::Vector3 r = (right * x + up * y - forward * depth) * s.scale;

        ForceResult result = {
            // TODO change up based on club type
            (forward + (up * 1.0f)) * 10 * stroke.strength * s.mass / h,
            r.CrossProduct(forward) * 2 * stroke.strength / h,
        };

        stroke.reset();
        return result;
    }
};