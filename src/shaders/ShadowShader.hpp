#pragma once

#include <Matrix.hpp>
#include <Shader.hpp>
#include <Vector3.hpp>

#include "structures/DrawContext.hpp"

class ShadowShader {
  private:
    static constexpr int SIZE = 4096;
    static constexpr float EXTENT = 200.0f;
    static constexpr float DISTANCE = 500.0f;
    static constexpr float SLOPE_BIAS = 2.0f;
    static constexpr float CONSTANT_BIAS = 2.0f;

    unsigned int fbo = 0;
    unsigned int depth = 0;

    void unload();
    void drawCasters(const DrawContext &ctx) const;

  public:
    static constexpr int UNIT = 12;

    raylib::Shader shader;
    raylib::Matrix lightVP = raylib::Matrix::Identity();

    ShadowShader();

    ShadowShader(const ShadowShader &) = delete;
    ShadowShader &operator=(const ShadowShader &) = delete;
    ShadowShader(ShadowShader &&other) noexcept;
    ShadowShader &operator=(ShadowShader &&other) noexcept;
    ~ShadowShader();

    void prepare(const DrawContext &ctx, const raylib::Vector3 &lightDir);

    void bind(const ::Shader &target, int mapLoc, int lightVPLoc) const;
    static void unbind();
};
