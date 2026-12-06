#include "shaders/SkyShader.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

#include <raylib.h>
#include <rlgl.h>

#include "arenas/Arena.hpp"
#include "shaders/ShaderSource.hpp"

namespace {

void setTexture3D(
    const ::Shader &shader,
    int loc,
    const Texture3D &texture,
    int unit
) {
    ::SetShaderValue(shader, loc, &unit, SHADER_UNIFORM_INT);
    texture.bind(unit);
}

} // namespace

SkyShader::SkyShader()
    : scatterShader(loadShader(
          RES_DIR "/shaders/fullscreen_vert.glsl",
          RES_DIR "/shaders/sky_scatter_frag.glsl"
      )),
      scattering(
          RES_DIR "/sky/scattering.dat",
          32,
          64,
          32,
          Texture3D::FORMAT_RGB16F,
          false
      ),
      worleyBubbly(
          RES_DIR "/sky/worley_bubbly.dat",
          64,
          64,
          64,
          Texture3D::FORMAT_R8,
          true
      ),
      worleySwirley(
          RES_DIR "/sky/worley_swirley.dat",
          64,
          64,
          64,
          Texture3D::FORMAT_R8,
          true
      ),
      cloudsNoise(RES_DIR "/sky/noise.png"),
      shader(loadShader(
          RES_DIR "/shaders/sky_vert.glsl",
          RES_DIR "/shaders/sky_frag.glsl"
      )) {
    cloudsNoise.GenMipmaps();
    cloudsNoise.SetFilter(TEXTURE_FILTER_TRILINEAR);
    cloudsNoise.SetWrap(TEXTURE_WRAP_REPEAT);

    const ::Shader &s = scatterShader;
    scatterLocs = ScatterLocs{
        ViewLocs::find(s, ""),
        ViewLocs::find(s, "history"),
        ::GetShaderLocation(s, "resolution"),
        ::GetShaderLocation(s, "sunDir"),
        ::GetShaderLocation(s, "frame"),
        ::GetShaderLocation(s, "weather.temperature"),
        ::GetShaderLocation(s, "weather.humidity"),
        ::GetShaderLocation(s, "weather.wind"),
        ::GetShaderLocation(s, "scatteringLut"),
        ::GetShaderLocation(s, "worleyBubbly"),
        ::GetShaderLocation(s, "worleySwirley"),
        ::GetShaderLocation(s, "cloudsNoise"),
        ::GetShaderLocation(s, "history"),
        ::GetShaderLocation(s, "historyWeight"),
    };

    compositeLocs = CompositeLocs{
        ::GetShaderLocation(shader, "viewPos"),
        ::GetShaderLocation(shader, "sunDir"),
        ::GetShaderLocation(shader, "exposure"),
        ::GetShaderLocation(shader, "resolution"),
        ::GetShaderLocation(shader, "skyBuffer"),
    };
}

SkyShader::View SkyShader::View::fromCamera(
    const raylib::Camera3D &camera,
    float aspect,
    const raylib::Vector2 &windOffset
) {
    raylib::Vector3 position = camera.position;
    raylib::Vector3 forward =
        (raylib::Vector3(camera.target) - position).Normalize();
    raylib::Vector3 right = forward.CrossProduct(camera.up).Normalize();
    raylib::Vector3 up = right.CrossProduct(forward);

    float tanHalfFov = std::tan(camera.fovy * DEG2RAD * 0.5f);
    return View{
        forward,
        right,
        up,
        raylib::Vector2(tanHalfFov * aspect, tanHalfFov),
        raylib::Vector2(position.x, position.z) * CLOUDS_SCALE,
        windOffset,
    };
}

SkyShader::ViewLocs SkyShader::ViewLocs::find(
    const ::Shader &shader,
    const std::string &prefix
) {
    auto loc = [&](std::string name) {
        if (!prefix.empty()) {
            name[0] = static_cast<char>(std::toupper(name[0]));
        }
        return ::GetShaderLocation(shader, (prefix + name).c_str());
    };
    return ViewLocs{
        loc("cameraForward"),
        loc("cameraRight"),
        loc("cameraUp"),
        loc("cameraTanHalfFov"),
        loc("cloudsOffset"),
        loc("windOffset"),
    };
}

void SkyShader::ViewLocs::set(const ::Shader &shader, const View &view) const {
    ::SetShaderValue(shader, forward, &view.forward, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(shader, right, &view.right, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(shader, up, &view.up, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(shader, tanHalfFov, &view.tanHalfFov, SHADER_UNIFORM_VEC2);
    ::SetShaderValue(
        shader, cloudsOffset, &view.cloudsOffset, SHADER_UNIFORM_VEC2
    );
    ::SetShaderValue(shader, windOffset, &view.windOffset, SHADER_UNIFORM_VEC2);
}

raylib::RenderTexture SkyShader::loadSkyBuffer(int width, int height) {
    ::RenderTexture2D target{};
    target.id = ::rlLoadFramebuffer();
    target.texture = ::Texture2D{
        ::rlLoadTexture(
            nullptr, width, height, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1
        ),
        width,
        height,
        1,
        PIXELFORMAT_UNCOMPRESSED_R16G16B16A16,
    };
    ::rlFramebufferAttach(
        target.id,
        target.texture.id,
        RL_ATTACHMENT_COLOR_CHANNEL0,
        RL_ATTACHMENT_TEXTURE2D,
        0
    );
    if (!::rlFramebufferComplete(target.id)) {
        ::TraceLog(LOG_WARNING, "SKY: Sky buffer framebuffer incomplete");
    }

    ::SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    ::SetTextureWrap(target.texture, TEXTURE_WRAP_CLAMP);
    return raylib::RenderTexture(target);
}

void SkyShader::resizeSkyBuffers(int width, int height) {
    for (raylib::RenderTexture &buffer : skyBuffers) {
        buffer = loadSkyBuffer(width, height);
    }
    historyValid = false;
}

void SkyShader::prepare(const DrawContext &ctx) {
    int renderWidth = ::GetRenderWidth();
    int renderHeight = ::GetRenderHeight();
    int width = std::max(1, static_cast<int>(renderWidth * resolutionScale));
    int height = std::max(1, static_cast<int>(renderHeight * resolutionScale));
    if (skyBuffers[0].texture.width != width ||
        skyBuffers[0].texture.height != height) {
        resizeSkyBuffers(width, height);
    }

    double now = ::GetTime();
    float dt = historyValid ? static_cast<float>(now - lastTime) : 0.0f;
    lastTime = now;
    windOffset -= ctx.arena.game.weather.wind * CLOUDS_SCALE * dt;

    float aspect = static_cast<float>(renderWidth) / renderHeight;
    View view = View::fromCamera(ctx.camera, aspect, windOffset);
    if (!historyValid) {
        historyView = view;
    }

    raylib::Vector2 resolution(width, height);
    float frameIndex = static_cast<float>(frame++ % 1024);
    float historyWeight = historyValid ? HISTORY_WEIGHT : 0.0f;

    const raylib::RenderTexture &history = skyBuffers[current];
    current = 1 - current;

    const ScatterLocs &loc = scatterLocs;
    const ::Shader &s = scatterShader;

    ::BeginTextureMode(skyBuffers[current]);
    ::rlDisableColorBlend();
    ::BeginShaderMode(s);

    loc.view.set(s, view);
    loc.historyView.set(s, historyView);
    ::SetShaderValue(s, loc.resolution, &resolution, SHADER_UNIFORM_VEC2);
    ::SetShaderValue(s, loc.sunDir, &sunDir, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(s, loc.frame, &frameIndex, SHADER_UNIFORM_FLOAT);
    ::SetShaderValue(
        s, loc.temperature, &weather.temperature, SHADER_UNIFORM_FLOAT
    );
    ::SetShaderValue(s, loc.humidity, &weather.humidity, SHADER_UNIFORM_FLOAT);
    ::SetShaderValue(s, loc.wind, &weather.wind, SHADER_UNIFORM_FLOAT);
    ::SetShaderValue(
        s, loc.historyWeight, &historyWeight, SHADER_UNIFORM_FLOAT
    );

    setTexture3D(s, loc.scatteringLut, scattering, SCATTERING_UNIT);
    setTexture3D(s, loc.worleyBubbly, worleyBubbly, WORLEY_BUBBLY_UNIT);
    setTexture3D(s, loc.worleySwirley, worleySwirley, WORLEY_SWIRLEY_UNIT);
    ::SetShaderValueTexture(s, loc.cloudsNoise, cloudsNoise);
    ::SetShaderValueTexture(s, loc.history, history.texture);

    ::DrawRectangle(0, 0, width, height, WHITE);
    ::EndShaderMode();

    for (int unit :
         {SCATTERING_UNIT, WORLEY_BUBBLY_UNIT, WORLEY_SWIRLEY_UNIT}) {
        Texture3D::unbind(unit);
    }
    ::rlEnableColorBlend();
    ::EndTextureMode();

    historyView = view;
    historyValid = true;
}

void SkyShader::draw(const DrawContext &ctx) const {
    const raylib::Vector3 &viewPos = ctx.camera.position;
    raylib::Vector2 resolution(::GetRenderWidth(), ::GetRenderHeight());
    const CompositeLocs &loc = compositeLocs;

    ::rlDrawRenderBatchActive();
    ::rlDisableDepthMask();
    ::rlDisableDepthTest();
    ::rlDisableBackfaceCulling();

    ::BeginShaderMode(shader);
    ::SetShaderValue(shader, loc.viewPos, &viewPos, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(shader, loc.sunDir, &sunDir, SHADER_UNIFORM_VEC3);
    ::SetShaderValue(shader, loc.exposure, &exposure, SHADER_UNIFORM_FLOAT);
    ::SetShaderValue(shader, loc.resolution, &resolution, SHADER_UNIFORM_VEC2);
    ::SetShaderValueTexture(shader, loc.skyBuffer, skyBuffers[current].texture);
    ::DrawCube(viewPos, CUBE_SIZE, CUBE_SIZE, CUBE_SIZE, WHITE);
    ::EndShaderMode();

    ::rlEnableBackfaceCulling();
    ::rlEnableDepthTest();
    ::rlEnableDepthMask();
}
