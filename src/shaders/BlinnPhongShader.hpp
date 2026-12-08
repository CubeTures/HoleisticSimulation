#pragma once

#include <array>
#include <cmath>
#include <string>
#include <vector>

#include <Color.hpp>
#include <Model.hpp>
#include <Shader.hpp>
#include <Texture.hpp>
#include <Vector3.hpp>
#include <rlgl.h>

#include "shaders/ShaderSource.hpp"
#include "shaders/ShadowShader.hpp"
#include "structures/DrawContext.hpp"

class BlinnPhongShader {
  private:
    static constexpr int MAX_LIGHTS = 4;

    enum LightType {
        LIGHT_DIRECTIONAL = 0,
        LIGHT_POINT = 1,
    };

    struct Light {
        bool enabled = false;
        LightType type = LIGHT_DIRECTIONAL;
        raylib::Vector3 position = raylib::Vector3::Zero();
        raylib::Vector3 target = raylib::Vector3::Zero();
        raylib::Color color = raylib::Color::White();
    };

    struct LightLocs {
        int enabled, type, position, target, color;
    };

    std::array<LightLocs, MAX_LIGHTS> lightLocs;
    int viewPosLoc, exposureLoc, kaLoc, kdLoc, ksLoc, sLoc, useNormalMapLoc;
    int shadowMapLoc, lightVPLoc;

    static float srgbToLinear(unsigned char v) {
        float x = v / 255.0f;
        return x <= 0.04045f ? x / 12.92f
                             : std::pow((x + 0.055f) / 1.055f, 2.4f);
    }

  public:
    struct Material {
        raylib::Vector3 ka, kd, ks;
        float s;
        int diffuseMap = -1;
        int normalMap = -1;

        static Material fromColor(
            const raylib::Color color,
            float ambient = 0.15f,
            float specular = 0.04f,
            float shininess = 32.0f
        ) {
            raylib::Vector3 c(
                srgbToLinear(color.r),
                srgbToLinear(color.g),
                srgbToLinear(color.b)
            );
            return Material{
                c * ambient,
                c,
                raylib::Vector3(specular, specular, specular),
                shininess,
            };
        }
    };

    static ::Texture2D diffuseTexture(
        const Material &mat,
        const std::vector<raylib::Texture> &textures
    ) {
        if (mat.diffuseMap >= 0) {
            return textures[mat.diffuseMap];
        }
        return ::Texture2D{
            rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        };
    }

    raylib::Shader shader;
    ShadowShader shadow;
    std::array<Light, MAX_LIGHTS> lights;
    float exposure = 1.0f;

    BlinnPhongShader()
        : shader(loadShader(
              RES_DIR "/shaders/blinn_phong_vert.glsl",
              RES_DIR "/shaders/blinn_phong_frag.glsl"
          )) {
        viewPosLoc = ::GetShaderLocation(shader, "viewPos");
        exposureLoc = ::GetShaderLocation(shader, "exposure");
        kaLoc = ::GetShaderLocation(shader, "ka");
        kdLoc = ::GetShaderLocation(shader, "kd");
        ksLoc = ::GetShaderLocation(shader, "ks");
        sLoc = ::GetShaderLocation(shader, "s");
        useNormalMapLoc = ::GetShaderLocation(shader, "useNormalMap");
        shadowMapLoc = ::GetShaderLocation(shader, "shadowMap");
        lightVPLoc = ::GetShaderLocation(shader, "lightVP");

        lights[0] = Light{
            true,
            LIGHT_DIRECTIONAL,
            raylib::Vector3(1, 3, 2),
            raylib::Vector3::Zero(),
            raylib::Color::White(),
        };

        for (int i = 0; i < MAX_LIGHTS; i++) {
            std::string p = "lights[" + std::to_string(i) + "].";
            lightLocs[i] = LightLocs{
                ::GetShaderLocation(shader, (p + "enabled").c_str()),
                ::GetShaderLocation(shader, (p + "type").c_str()),
                ::GetShaderLocation(shader, (p + "position").c_str()),
                ::GetShaderLocation(shader, (p + "target").c_str()),
                ::GetShaderLocation(shader, (p + "color").c_str()),
            };
        }
    }

    void setView(const raylib::Vector3 &viewPos) const {
        ::SetShaderValue(shader, viewPosLoc, &viewPos, SHADER_UNIFORM_VEC3);
    }

    void setExposure() const {
        ::SetShaderValue(shader, exposureLoc, &exposure, SHADER_UNIFORM_FLOAT);
    }

    void setLights() const {
        for (int i = 0; i < MAX_LIGHTS; i++) {
            const Light &l = lights[i];
            const LightLocs &loc = lightLocs[i];

            int enabled = l.enabled ? 1 : 0;
            int type = static_cast<int>(l.type);
            ::Vector4 color = ColorNormalize(l.color);

            ::SetShaderValue(shader, loc.enabled, &enabled, SHADER_UNIFORM_INT);
            ::SetShaderValue(shader, loc.type, &type, SHADER_UNIFORM_INT);
            ::SetShaderValue(
                shader, loc.position, &l.position, SHADER_UNIFORM_VEC3
            );
            ::SetShaderValue(
                shader, loc.target, &l.target, SHADER_UNIFORM_VEC3
            );
            ::SetShaderValue(shader, loc.color, &color, SHADER_UNIFORM_VEC4);
        }
    }

    void setMaterial(const Material &mat) const {
        ::SetShaderValue(shader, kaLoc, &mat.ka, SHADER_UNIFORM_VEC3);
        ::SetShaderValue(shader, kdLoc, &mat.kd, SHADER_UNIFORM_VEC3);
        ::SetShaderValue(shader, ksLoc, &mat.ks, SHADER_UNIFORM_VEC3);
        ::SetShaderValue(shader, sLoc, &mat.s, SHADER_UNIFORM_FLOAT);

        int useNormalMap = mat.normalMap >= 0 ? 1 : 0;
        ::SetShaderValue(
            shader, useNormalMapLoc, &useNormalMap, SHADER_UNIFORM_INT
        );
    }

    void bind(
        const ::Model &model,
        const Material &mat,
        const std::vector<raylib::Texture> &textures
    ) const {
        ::Texture2D diffuse = diffuseTexture(mat, textures);

        ::Texture2D normal{};
        if (mat.normalMap >= 0) {
            normal = textures[mat.normalMap];
        }

        for (int i = 0; i < model.materialCount; i++) {
            model.materials[i].shader = shader;
            model.materials[i].maps[MATERIAL_MAP_DIFFUSE].texture = diffuse;
            model.materials[i].maps[MATERIAL_MAP_NORMAL].texture = normal;
        }
    }

    void prepare(const DrawContext &ctx) {
        shadow.prepare(ctx, lights[0].position - lights[0].target);
    }

    void beginMode(const DrawContext &ctx) const {
        setView(ctx.camera.position);
        setExposure();
        setLights();
        shadow.bind(shader, shadowMapLoc, lightVPLoc);
    }

    void draw(const DrawContext &ctx) const;

    void endMode() const {
        ShadowShader::unbind();
    }
};