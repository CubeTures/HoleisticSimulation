#pragma once

#include <array>
#include <string>

#include <Camera3D.hpp>
#include <RenderTexture.hpp>
#include <Shader.hpp>
#include <Texture.hpp>
#include <Vector2.hpp>
#include <Vector3.hpp>

#include "assets/Texture3D.hpp"
#include "structures/DrawContext.hpp"

class SkyShader {
  private:
    static constexpr float CUBE_SIZE = 2.0f;
    static constexpr float CLOUDS_SCALE = 10.0f;
    static constexpr float HISTORY_WEIGHT = 0.95f;

    static constexpr int SCATTERING_UNIT = 5;
    static constexpr int WORLEY_BUBBLY_UNIT = 6;
    static constexpr int WORLEY_SWIRLEY_UNIT = 7;

    struct View {
        raylib::Vector3 forward, right, up;
        raylib::Vector2 tanHalfFov;
        raylib::Vector2 cloudsOffset;
        raylib::Vector2 windOffset;

        static View fromCamera(
            const raylib::Camera3D &camera,
            float aspect,
            const raylib::Vector2 &windOffset
        );
    };

    struct ViewLocs {
        int forward, right, up, tanHalfFov, cloudsOffset, windOffset;

        static ViewLocs find(const ::Shader &shader, const std::string &prefix);
        void set(const ::Shader &shader, const View &view) const;
    };

    struct ScatterLocs {
        ViewLocs view, historyView;
        int resolution, sunDir, frame;
        int temperature, humidity, wind;
        int scatteringLut, worleyBubbly, worleySwirley, cloudsNoise;
        int history, historyWeight;
    };

    struct CompositeLocs {
        int viewPos, sunDir, exposure, resolution, skyBuffer;
    };

    raylib::Shader scatterShader;
    ScatterLocs scatterLocs;
    CompositeLocs compositeLocs;

    Texture3D scattering, worleyBubbly, worleySwirley;
    raylib::Texture cloudsNoise;
    std::array<raylib::RenderTexture, 2> skyBuffers;
    int current = 0;
    int frame = 0;
    bool historyValid = false;
    View historyView{};
    raylib::Vector2 windOffset{0.0f, 0.0f};
    double lastTime = 0.0;

    static raylib::RenderTexture loadSkyBuffer(int width, int height);
    void resizeSkyBuffers(int width, int height);

  public:
    struct Weather {
        float temperature = 0.5f;
        float humidity = 0.5f;
        float wind = 0.3f;
    };

    raylib::Shader shader;
    raylib::Vector3 sunDir = raylib::Vector3(1, 3, 2).Normalize();
    Weather weather;
    float exposure = 1.0f;
    float resolutionScale = 0.5f;

    SkyShader();

    void setSun(const raylib::Vector3 &dir) {
        sunDir = dir.Normalize();
    }

    void prepare(const DrawContext &ctx);

    void beginMode(const DrawContext &) const {
    }

    void draw(const DrawContext &ctx) const;

    void endMode() const {
    }
};
