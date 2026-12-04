#pragma once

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

        ForceResult result = {
            raylib::Vector3(0, 10, 0) * stroke.strength * s.mass / h,
            raylib::Vector3::Zero(),
        };

        stroke.reset();
        return result;
    }
};