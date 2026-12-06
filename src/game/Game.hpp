#pragma once

#include <cmath>

#include "game/Stroke.hpp"
#include "game/Weather.hpp"
#include <Vector2.hpp>
#include <raylib.h>

class Game {
  public:
    Stroke stroke;
    Weather weather;
};
