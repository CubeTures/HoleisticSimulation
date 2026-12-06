#ifndef INCLUDE_MATH
#define INCLUDE_MATH

#define PI     3.14159265
#define TAU    6.28318531
#define RCP_PI 0.31830989
#define DEG    (PI / 180.0)

float sqr(float x) { return x * x; }
float max0(float x) { return max(x, 0.0); }
float clamp01(float x) { return clamp(x, 0.0, 1.0); }
vec2 clamp01(vec2 x) { return clamp(x, 0.0, 1.0); }
vec3 clamp01(vec3 x) { return clamp(x, 0.0, 1.0); }
float pow1d5(float x) { return x * sqrt(x); }
float pow5(float x) { return sqr(sqr(x)) * x; }

float linear_step(float edge0, float edge1, float x) {
    return clamp01((x - edge0) / (edge1 - edge0));
}

float cubic_smooth(float x) { return sqr(x) * (3.0 - 2.0 * x); }

float dampen(float x) {
    x = clamp01(x);
    return x * (2.0 - x);
}

float lift(float x, float amount) {
    return (x + x * amount) / (1.0 + x * amount);
}

float pulse(float x, float center, float width) {
    x = abs(x - center) / width;
    return x > 1.0 ? 0.0 : 1.0 - cubic_smooth(x);
}

float length_squared(vec3 v) { return dot(v, v); }

vec2 hash2(vec3 p3) {
    p3 = fract(p3 * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xx + p3.yz) * p3.zy);
}

#endif
