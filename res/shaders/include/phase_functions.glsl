#ifndef INCLUDE_PHASE_FUNCTIONS
#define INCLUDE_PHASE_FUNCTIONS

#include "math.glsl"

const float isotropic_phase = 0.25 / PI;

float henyey_greenstein_phase(float nu, float g) {
    float gg = g * g;

    return (isotropic_phase - isotropic_phase * gg)
        / pow1d5(1.0 + gg - 2.0 * g * nu);
}

float klein_nishina_phase(float nu, float e) {
    return e / (TAU * (e - e * nu + 1.0) * log(2.0 * e + 1.0));
}

float nvidia_phase_area(float nu, float g, float a, float radius) {
    float radius_eff = max(radius, 1e-6);
    float cosr = cos(radius_eff);
    float sinr = sin(radius_eff);
    float mu = nu * cosr + sqrt(max(0.0, 1.0 - nu * nu)) * sinr;
    if (nu > cosr) {
        mu = 1.0;
    }
    float gg = g * g;
    return ((1.0 - gg) * (1.0 + a * mu * mu))
        / (PI * pow1d5(1.0 + gg - 2.0 * g * mu) * 4.0
           * (1.0 + a * (1.0 + 2.0 * gg) / 3.0));
}

#endif
