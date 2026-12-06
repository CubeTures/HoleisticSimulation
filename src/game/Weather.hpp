#pragma once

#include "Vector2.hpp"
#include "Vector3.hpp"

class Weather {
  public:
    raylib::Vector2 wind =
        raylib::Vector2(std::cos(30 * DEG2RAD), std::sin(30 * DEG2RAD)) * 2.5f;

    raylib::Vector3 wind3D() {
        return {wind.x, 0, wind.y};
    }
};