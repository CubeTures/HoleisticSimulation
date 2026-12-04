#pragma once

#include "Color.hpp"
#include "Vector2.hpp"
#include <raylib.h>

#include "graphics/BaseGraphics.hpp"
#include "structures/State.hpp"

class PlaneGraphics : public BaseGraphics {
  public:
    void draw(const State &state) const {
        ::DrawPlane(
            state.position, raylib::Vector2(100, 100), raylib::Color::White()
        );
    }
};