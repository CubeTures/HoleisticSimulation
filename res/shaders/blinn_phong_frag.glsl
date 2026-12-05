#version 330

in vec3 fragPosition;
in vec3 fragNormal;

uniform vec3 viewPos;

#define MAX_LIGHTS        4
#define LIGHT_DIRECTIONAL 0
#define LIGHT_POINT       1

#define PI     3.14159265
#define RCP_PI 0.31830989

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

out vec4 finalColor;

float sqr(float x) { return x * x; }
float pow5(float x) { float x2 = x * x; return x2 * x2 * x; }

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
        = max(facing, 0.0) * (-0.2 * facing + 0.45) * (1.0 / NoH + 2.0);
    float single_smooth
        = (1.0 - fresnel_nl) * (1.0 - fresnel_nv) / energy_conservation_factor;

    float single = mix(single_smooth, single_rough, roughness) * RCP_PI;
    float multi = 0.1159 * roughness;

    return albedo * (albedo * multi + single);
}

void main()
{
    vec3 n = normalize(fragNormal);
    vec3 e = normalize(viewPos - fragPosition);

    float alpha_sq = 2.0 / (s + 2.0);
    float alpha = sqrt(alpha_sq);
    float f0 = clamp((ks.r + ks.g + ks.b) / 3.0, 0.0, 0.99);

    vec3 color = ka;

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

        vec3 cd = diffuse_hammon(kd, alpha, f0, NoL, NoV, NoH, LoV);

        float d = distribution_ggx(NoH * NoH, alpha_sq);
        float v = v2_smith_ggx(max(NoL, 1e-2), NoV, alpha_sq);
        vec3 cs = min(d * v * fresnel_schlick(LoH, ks), vec3(4.0));

        color += (cd + cs) * NoL * PI * lights[i].color.rgb;
    }

    finalColor = vec4(color, 1.0);
}
