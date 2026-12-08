#version 330

#include "include/math.glsl"
#include "include/color.glsl"
#include "include/shadow.glsl"

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec3 fragNormal;
in vec4 fragTangent;

uniform vec3 viewPos;

#define MAX_LIGHTS        4
#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT       1
#define SHADOW_LIGHT      0

#define GROUND_AMBIENT    0.4

struct Light {
    int enabled;
    int type;
    vec3 position;
    vec3 target;
    vec4 color;
};

uniform Light lights[MAX_LIGHTS];

uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float s;
uniform float exposure;

uniform sampler2D texture0;
uniform sampler2D texture2;
uniform int useNormalMap;

out vec4 finalColor;

float f0_to_ior(float f0) {
    float sqrt_f0 = sqrt(f0) * 0.99999;
    return (1.0 + sqrt_f0) / (1.0 - sqrt_f0);
}

float distribution_ggx(float NoH_sq, float alpha_sq) {
    return alpha_sq / (PI * sqr(1.0 - NoH_sq + NoH_sq * alpha_sq));
}

float v2_smith_ggx(float NoL, float NoV, float alpha_sq) {
    float ggx_l = NoV * sqrt((-NoL * alpha_sq + NoL) * NoL + alpha_sq);
    float ggx_v = NoL * sqrt((-NoV * alpha_sq + NoV) * NoV + alpha_sq);
    return 0.5 / (ggx_l + ggx_v);
}

vec3 fresnel_schlick(float cos_theta, vec3 f0) {
    float f = pow5(1.0 - cos_theta);
    return f + f0 * (1.0 - f);
}

float fresnel_dielectric(float cos_theta, float f0) {
    float n = f0_to_ior(f0);
    float g_sq = sqr(n) + sqr(cos_theta) - 1.0;
    if (g_sq < 0.0) {
        return 1.0;
    }

    float g = sqrt(g_sq);
    float a = g - cos_theta;
    float b = g + cos_theta;

    return 0.5 * sqr(a / b)
        * (1.0 + sqr((b * cos_theta - 1.0) / (a * cos_theta + 1.0)));
}

vec3 diffuse_hammon(
    vec3 albedo,
    float roughness,
    float f0,
    float NoL,
    float NoV,
    float NoH,
    float LoV
) {
    float facing = 0.5 * LoV + 0.5;

    float fresnel_nl = fresnel_dielectric(max(NoL, 1e-2), f0);
    float fresnel_nv = fresnel_dielectric(max(NoV, 1e-2), f0);
    float energy_conservation_factor
        = 1.0 - (4.0 * sqrt(f0) + 5.0 * f0 * f0) * (1.0 / 9.0);

    float single_rough
        = max0(facing) * (-0.2 * facing + 0.45) * (1.0 / NoH + 2.0);
    float single_smooth
        = (1.0 - fresnel_nl) * (1.0 - fresnel_nv) / energy_conservation_factor;

    float single = mix(single_smooth, single_rough, roughness) * RCP_PI;
    float multi = 0.1159 * roughness;

    return albedo * (albedo * multi + single);
}

void main()
{
    vec3 n = normalize(fragNormal);
    if (useNormalMap != 0) {
        vec3 t = normalize(fragTangent.xyz - n * dot(n, fragTangent.xyz));
        vec3 b = cross(n, t) * fragTangent.w;
        vec3 m = texture(texture2, fragTexCoord).rgb * 2.0 - 1.0;
        n = normalize(mat3(t, b, n) * m);
    }
    vec3 e = normalize(viewPos - fragPosition);

    vec4 diffuseSample = texture(texture0, fragTexCoord);
    if (diffuseSample.a < 0.5) {
        discard;
    }
    vec3 albedo = srgb_to_linear(diffuseSample.rgb);
    vec3 kaTex = ka * albedo;
    vec3 kdTex = kd * albedo;

    float alpha_sq = 2.0 / (s + 2.0);
    float alpha = sqrt(alpha_sq);
    float f0 = clamp((ks.r + ks.g + ks.b) / 3.0, 0.0, 0.99);

    vec3 color = kaTex * mix(GROUND_AMBIENT, 1.0, 0.5 + 0.5 * n.y);

    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (lights[i].enabled == 0) continue;

        vec3 l;
        if (lights[i].type == LIGHT_DIRECTIONAL) {
            l = -normalize(lights[i].target - lights[i].position);
        } else {
            l = normalize(lights[i].position - fragPosition);
        }
        vec3 h = normalize(l + e);

        float NoL = dot(n, l);
        if (NoL <= 0.0) continue;

        float NoV = max(dot(n, e), 1e-2);
        float NoH = max(dot(n, h), 1e-2);
        float LoV = dot(l, e);
        float LoH = clamp(dot(l, h), 0.0, 1.0);

        float visibility = 1.0;
        if (i == SHADOW_LIGHT) {
            visibility = shadow_visibility(fragPosition, normalize(fragNormal), l);
            if (visibility <= 0.0) continue;
        }

        vec3 cd = diffuse_hammon(kdTex, alpha, f0, NoL, NoV, NoH, LoV);

        float d = distribution_ggx(NoH * NoH, alpha_sq);
        float v = v2_smith_ggx(max(NoL, 1e-2), NoV, alpha_sq);
        vec3 cs = min(d * v * fresnel_schlick(LoH, ks), vec3(4.0));

        color += (cd + cs) * NoL * PI * visibility * lights[i].color.rgb;
    }

    color = tonemap_lottes(max(color * exposure, 0.0));
    finalColor = vec4(linear_to_srgb(clamp01(color)), 1.0);
}
