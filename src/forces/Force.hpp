#pragma once

#include <variant>

#include "forces/FlockForce.hpp"
#include "forces/FunctionalForce.hpp"
#include "forces/StrokeForce.hpp"

using Force = std::variant<FunctionalForce, StrokeForce, FlockForce>;