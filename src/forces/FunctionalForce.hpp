#pragma once

#include <functional>

#include <Vector3.hpp>

#include "forces/ForceResult.hpp"
#include "structures/State.hpp"

class FunctionalForce {
  private:
    using Fn = std::function<ForceResult(const State &)>;
    Fn fn;

  public:
    FunctionalForce(Fn fn) : fn(fn) {
    }

    ForceResult at(const State &state) const {
        return fn(state);
    }
};