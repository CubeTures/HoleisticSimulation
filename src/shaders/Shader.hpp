#pragma once

#include <concepts>

#include "shaders/BlinnPhongShader.hpp"
#include "shaders/ParticleShader.hpp"
#include "shaders/SkyShader.hpp"
#include "structures/DrawContext.hpp"

template <typename T>
concept IShader =
    std::movable<T> && requires(T &m, const T &t, const DrawContext &ctx) {
        { m.prepare(ctx) } -> std::same_as<void>;
        { t.beginMode(ctx) } -> std::same_as<void>;
        { t.draw(ctx) } -> std::same_as<void>;
        { t.endMode() } -> std::same_as<void>;
    };

static_assert(IShader<BlinnPhongShader>);
static_assert(IShader<ParticleShader>);
static_assert(IShader<SkyShader>);
