#ifndef INCLUDE_SHADOW
#define INCLUDE_SHADOW

#include "math.glsl"

#define SHADOW_NORMAL_OFFSET 0.2
#define SHADOW_DEPTH_BIAS    0.00005
#define SHADOW_FADE_START    0.85
#define SHADOW_PCF_RADIUS    1

uniform sampler2DShadow shadowMap;
uniform mat4 lightVP;

float shadow_visibility(vec3 position, vec3 normal, vec3 l) {
    float NoL = clamp01(dot(normal, l));
    vec3 offset = normal * SHADOW_NORMAL_OFFSET * (1.0 - NoL);
    vec4 clip = lightVP * vec4(position + offset, 1.0);
    vec3 coord = clip.xyz / clip.w * 0.5 + 0.5;

    if (coord.z >= 1.0) {
        return 1.0;
    }

    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float ref = coord.z - SHADOW_DEPTH_BIAS;
    float sum = 0.0;
    float count = 0.0;
    for (int x = -SHADOW_PCF_RADIUS; x <= SHADOW_PCF_RADIUS; x++) {
        for (int y = -SHADOW_PCF_RADIUS; y <= SHADOW_PCF_RADIUS; y++) {
            vec2 uv = coord.xy + vec2(x, y) * texel;
            sum += texture(shadowMap, vec3(uv, ref));
            count += 1.0;
        }
    }
    float visibility = sum / count;

    vec2 edge = abs(coord.xy * 2.0 - 1.0);
    float fade = linear_step(SHADOW_FADE_START, 1.0, max(edge.x, edge.y));
    return mix(visibility, 1.0, fade);
}

#endif
