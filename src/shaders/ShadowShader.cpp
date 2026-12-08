#include "shaders/ShadowShader.hpp"

#include <cmath>
#include <utility>
#include <variant>

#include <external/glad.h>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "arenas/Arena.hpp"
#include "graphics/MeshGraphics.hpp"
#include "graphics/PlaneGraphics.hpp"
#include "shaders/BlinnPhongShader.hpp"
#include "shaders/ShaderSource.hpp"

ShadowShader::ShadowShader()
    : shader(loadShader(
          RES_DIR "/shaders/shadow_vert.glsl",
          RES_DIR "/shaders/shadow_frag.glsl"
      )) {
    const float border[4] = {1.0f, 1.0f, 1.0f, 1.0f};

    glGenTextures(1, &depth);
    glBindTexture(GL_TEXTURE_2D, depth);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_DEPTH_COMPONENT24,
        SIZE,
        SIZE,
        0,
        GL_DEPTH_COMPONENT,
        GL_UNSIGNED_INT,
        nullptr
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE
    );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(
        GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0
    );
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        ::TraceLog(LOG_WARNING, "SHADOW: Shadow map framebuffer incomplete");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

ShadowShader::ShadowShader(ShadowShader &&other) noexcept
    : fbo(std::exchange(other.fbo, 0)), depth(std::exchange(other.depth, 0)),
      shader(std::move(other.shader)), lightVP(other.lightVP) {
}

ShadowShader &ShadowShader::operator=(ShadowShader &&other) noexcept {
    if (this != &other) {
        unload();
        fbo = std::exchange(other.fbo, 0);
        depth = std::exchange(other.depth, 0);
        shader = std::move(other.shader);
        lightVP = other.lightVP;
    }
    return *this;
}

ShadowShader::~ShadowShader() {
    unload();
}

void ShadowShader::unload() {
    if (fbo) {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }
    if (depth) {
        glDeleteTextures(1, &depth);
        depth = 0;
    }
}

void ShadowShader::prepare(
    const DrawContext &ctx,
    const raylib::Vector3 &lightDir
) {
    raylib::Vector3 dir = lightDir.Normalize();
    raylib::Vector3 up = std::abs(dir.y) > 0.99f ? raylib::Vector3(0, 0, 1)
                                                 : raylib::Vector3(0, 1, 0);
    raylib::Vector3 center = ctx.camera.target;

    raylib::Matrix view =
        raylib::Matrix::LookAt(center + dir * DISTANCE, center, up);
    raylib::Vector3 local = center.Transform(view);
    float texel = 2.0f * EXTENT / SIZE;
    view = view * raylib::Matrix::Translate(
                      std::round(local.x / texel) * texel - local.x,
                      std::round(local.y / texel) * texel - local.y,
                      0.0f
                  );

    raylib::Matrix projection = raylib::Matrix::Ortho(
        -EXTENT, EXTENT, -EXTENT, EXTENT, 0.0f, 2.0f * DISTANCE
    );
    lightVP = view * projection;

    ::RenderTexture2D target{
        fbo,
        ::Texture2D{depth, SIZE, SIZE, 1, 0},
        ::Texture2D{},
    };
    ::BeginTextureMode(target);
    glClear(GL_DEPTH_BUFFER_BIT);

    ::rlMatrixMode(RL_PROJECTION);
    ::rlLoadIdentity();
    ::rlMultMatrixf(MatrixToFloat(projection));
    ::rlMatrixMode(RL_MODELVIEW);
    ::rlLoadIdentity();
    ::rlMultMatrixf(MatrixToFloat(view));

    ::rlEnableDepthTest();
    ::rlDisableBackfaceCulling();
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(SLOPE_BIAS, CONSTANT_BIAS);

    drawCasters(ctx);

    ::rlDrawRenderBatchActive();
    glDisable(GL_POLYGON_OFFSET_FILL);
    ::rlEnableBackfaceCulling();
    ::rlDisableDepthTest();
    ::EndTextureMode();
}

void ShadowShader::drawCasters(const DrawContext &ctx) const {
    using Material = BlinnPhongShader::Material;
    const Arena &arena = ctx.arena;

    for (const Mapping &m : arena._map) {
        if (const auto *g = std::get_if<MeshGraphics>(&arena.graphics[m.id])) {
            const auto *mat = std::get_if<Material>(&g->material);
            if (!mat) {
                continue;
            }

            const MeshAsset &asset = arena.assets.at(m.asset);
            ::Texture2D diffuse =
                BlinnPhongShader::diffuseTexture(*mat, arena.textures);
            for (int i = 0; i < asset.model.materialCount; i++) {
                asset.model.materials[i].shader = shader;
                asset.model.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture =
                    diffuse;
            }
            g->draw(arena.entities[m.id], asset);
        } else if (const auto *g =
                       std::get_if<PlaneGraphics>(&arena.graphics[m.id])) {
            const auto *mat = std::get_if<Material>(&g->material);
            if (!mat) {
                continue;
            }

            ::BeginShaderMode(shader);
            g->draw(
                arena.entities[m.id],
                BlinnPhongShader::diffuseTexture(*mat, arena.textures)
            );
            ::EndShaderMode();
        }
    }
}

void ShadowShader::bind(const ::Shader &target, int mapLoc, int lightVPLoc)
    const {
    int unit = UNIT;
    ::SetShaderValue(target, mapLoc, &unit, SHADER_UNIFORM_INT);
    ::SetShaderValueMatrix(target, lightVPLoc, lightVP);
    glActiveTexture(GL_TEXTURE0 + UNIT);
    glBindTexture(GL_TEXTURE_2D, depth);
    glActiveTexture(GL_TEXTURE0);
}

void ShadowShader::unbind() {
    glActiveTexture(GL_TEXTURE0 + UNIT);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
}
