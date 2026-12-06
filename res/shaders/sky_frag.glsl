#version 330

#include "include/atmosphere.glsl"
#include "include/color.glsl"

in vec3 fragPosition;

uniform vec3 viewPos;
uniform vec3 sunDir;
uniform float exposure;
uniform vec2 resolution;
uniform sampler2D skyBuffer;

out vec4 finalColor;

vec4 sample_tent(sampler2D tex, vec2 uv) {
    vec2 offset = 0.5 / vec2(textureSize(tex, 0));

    return 0.25
        * (texture(tex, uv + vec2(-offset.x, -offset.y))
           + texture(tex, uv + vec2(offset.x, -offset.y))
           + texture(tex, uv + vec2(-offset.x, offset.y))
           + texture(tex, uv + vec2(offset.x, offset.y)));
}

void main()
{
    vec3 ray_dir = normalize(fragPosition - viewPos);
    vec4 sky = sample_tent(skyBuffer, gl_FragCoord.xy / resolution);

    vec3 sun = draw_sun(ray_dir, sunDir, get_sun_color(sunDir))
        * atmosphere_transmittance(ray_dir.y, planet_radius);
    vec3 color = sky.rgb + sun * sky.a;

    color = tonemap_lottes(max(color * exposure, 0.0)) * rec2020_to_rec709;
    finalColor = vec4(linear_to_srgb(clamp01(color)), 1.0);
}
