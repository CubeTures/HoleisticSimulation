#pragma once

#include <cstdint>
#include <variant>

#include <Vector3.hpp>

struct NoneCollider {};
struct SphereCollider {};
struct PlaneCollider {};
struct MeshCollider {};

using Collider =
    std::variant<NoneCollider, SphereCollider, PlaneCollider, MeshCollider>;

namespace Layer {
constexpr uint32_t Default = 1 << 0;
constexpr uint32_t Ball = 1 << 1;
constexpr uint32_t Particle = 1 << 2;
constexpr uint32_t All = 0xFFFFFFFF;
} // namespace Layer
