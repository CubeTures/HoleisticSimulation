#pragma once

#include <Vector3.hpp>

#include "forces/ForceResult.hpp"
#include "structures/State.hpp"

// forward reference
struct Arena;

class FlockForce {
  public:
    ForceResult at(const Arena &arena, const State &state) const {
        // TODO implement in a cpp
        return {
            raylib::Vector3::Zero(),
            raylib::Vector3::Zero(),
        };
    }
};