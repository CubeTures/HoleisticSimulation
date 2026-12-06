#version 330

#include "include/atmosphere.glsl"
#include "include/clouds.glsl"

uniform vec2 resolution;
uniform vec3 cameraForward;
uniform vec3 cameraRight;
uniform vec3 cameraUp;
uniform vec2 cameraTanHalfFov;
uniform vec3 sunDir;
uniform float frame;

uniform sampler2D history;
uniform float historyWeight;
uniform vec3 historyCameraForward;
uniform vec3 historyCameraRight;
uniform vec3 historyCameraUp;
uniform vec2 historyCameraTanHalfFov;
uniform vec2 historyCloudsOffset;
uniform float historyTime;

out vec4 finalColor;

vec3 screen_to_dir(vec2 frag_coord) {
    vec2 ndc = frag_coord / resolution * 2.0 - 1.0;
    return normalize(
        cameraForward + ndc.x * cameraTanHalfFov.x * cameraRight
        + ndc.y * cameraTanHalfFov.y * cameraUp
    );
}

float blue_noise_dither() {
    const float golden_ratio_conjugate = 0.61803399;

    float noise = texelFetch(cloudsNoise, ivec2(gl_FragCoord.xy) & 511, 0).b;
    return fract(noise + frame * golden_ratio_conjugate);
}

vec3 clouds_history_dir(
    vec3 ray_dir,
    vec3 viewer_pos,
    float apparent_distance
) {
    if (apparent_distance >= 1e6) {
        return ray_dir;
    }

    vec2 motion = (cloudsOffset + clouds_wind_offset(time))
        - (historyCloudsOffset + clouds_wind_offset(historyTime));
    vec3 hit = viewer_pos + ray_dir * apparent_distance;
    hit.xz += motion;

    return normalize(hit - viewer_pos);
}

vec4 reproject_history(vec3 ray_dir, out float weight) {
    vec3 view = vec3(
        dot(ray_dir, historyCameraRight),
        dot(ray_dir, historyCameraUp),
        dot(ray_dir, historyCameraForward)
    );
    vec2 uv = view.xy / (view.z * historyCameraTanHalfFov) * 0.5 + 0.5;

    bool valid = view.z > 0.0 && clamp01(uv) == uv;
    weight = valid ? historyWeight : 0.0;

    return texture(history, uv);
}

void main()
{
    vec2 jitter = fract(vec2(0.75487767, 0.56984029) * frame) - 0.5;
    vec3 center_dir = screen_to_dir(gl_FragCoord.xy);
    vec3 ray_dir = screen_to_dir(gl_FragCoord.xy + jitter);

    init_clouds(sunDir);

    vec3 sun_color = get_sun_color(sunDir);
    vec3 sky_color = atmosphere_scattering(
                         normalize(vec3(0.0, 1.0, -0.8)), sun_color, sunDir
                     )
        * TAU * 1.13;
    vec3 atmosphere = atmosphere_scattering(ray_dir, sun_color, sunDir);

    const vec3 air_viewer_pos = vec3(0.0, planet_radius, 0.0);
    CloudsResult clouds = draw_cumulus_clouds(
        air_viewer_pos,
        ray_dir,
        atmosphere,
        sunDir,
        sun_color,
        sky_color,
        blue_noise_dither()
    );

    vec4 current = vec4(
        atmosphere * clouds.transmittance + clouds.scattering,
        clouds.transmittance
    );

    float weight;
    vec3 history_dir = clouds_history_dir(
        center_dir, air_viewer_pos, clouds.apparent_distance
    );
    vec4 previous = reproject_history(history_dir, weight);

    finalColor = mix(current, previous, weight);
}
