#pragma once

#include <utility>

#include "Vector3.hpp"

using ForceResult = std::pair<raylib::Vector3, raylib::Vector3>;

const ForceResult NO_FORCE_RESULT = ForceResult{
    raylib::Vector3::Zero(),
    raylib::Vector3::Zero(),
};