#pragma once

#include <cmath>

#include "Vector3.hpp"
#include "game/Stroke.hpp"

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

        ForceResult result = {
            (forward + up) * 10 * stroke.strength * s.mass / h,
            raylib::Vector3::Zero(),
        };

        stroke.reset();
        return result;
    }
};