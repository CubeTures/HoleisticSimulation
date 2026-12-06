#pragma once

#include <utility>

#include "shaders/BlinnPhongShader.hpp"
#include "shaders/ParticleShader.hpp"
#include "shaders/Renderer.hpp"
#include "shaders/SkyShader.hpp"

inline auto initRenderer() {
    BlinnPhongShader phong;
    SkyShader sky;
    sky.setSun(phong.lights[0].position - phong.lights[0].target);
    sky.weather.humidity = 0.7f;
    return Renderer(std::move(sky), std::move(phong), ParticleShader{});
}
