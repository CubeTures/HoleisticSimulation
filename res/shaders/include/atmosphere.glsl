#ifndef INCLUDE_ATMOSPHERE
#define INCLUDE_ATMOSPHERE

/*
 * Atmosphere ported from Photon Shaders by SixthSurge, see res/sky/LICENSE-photon
 *
 * Mapping functions from Eric Bruneton's 2020 atmosphere implementation
 * https://ebruneton.github.io/precomputed_atmospheric_scattering/atmosphere/functions.glsl.html
 *
 * License:
 * Copyright (c) 2017 Eric Bruneton
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software without
 * specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "math.glsl"
#include "phase_functions.glsl"

uniform sampler3D scatteringLut;

const float sun_angular_radius = 2.0 * DEG;

const vec3 sunlight_color = vec3(1.051, 0.985, 0.940);

const ivec3 scattering_res = ivec3(16, 64, 32);

const float min_mu_s = -0.35;

const float planet_radius = 6371e3;
const float atmosphere_inner_radius = planet_radius - 1e3;
const float atmosphere_outer_radius = planet_radius + 110e3;
const float atmosphere_thickness
    = atmosphere_outer_radius - atmosphere_inner_radius;
const float atmosphere_inner_radius_sq
    = atmosphere_inner_radius * atmosphere_inner_radius;
const float atmosphere_outer_radius_sq
    = atmosphere_outer_radius * atmosphere_outer_radius;

const vec2 air_scale_heights = vec2(8.4e3, 1.25e3);

const mat3 xyz_to_rec709 = mat3(
    3.2406, -1.5372, -0.4986,
    -0.9689, 1.8758, 0.0415,
    0.0557, -0.2040, 1.0570
);
const mat3 rec709_to_xyz = mat3(
    0.4124, 0.3576, 0.1805,
    0.2126, 0.7152, 0.0722,
    0.0193, 0.1192, 0.9505
);
const mat3 xyz_to_rec2020 = mat3(
    1.7166084, -0.3556621, -0.2533601,
    -0.6666829, 1.6164776, 0.0157685,
    0.0176422, -0.0427763, 0.94222867
);
const mat3 rec2020_to_xyz = mat3(
    0.6369736, 0.1446172, 0.1688585,
    0.2627066, 0.6779996, 0.0592938,
    0.0000000, 0.0280728, 1.0608437
);
const mat3 rec709_to_rec2020 = rec709_to_xyz * xyz_to_rec2020;
const mat3 rec2020_to_rec709 = rec2020_to_xyz * xyz_to_rec709;

const vec3 luminance_weights_rec2020 = vec3(0.2627, 0.6780, 0.0593);

const vec3 air_rayleigh_coefficient
    = vec3(8.059375432e-06, 1.671209429e-05, 4.080133294e-05)
    * rec709_to_rec2020;
const vec3 air_mie_coefficient
    = vec3(1.666442358e-06, 1.812685127e-06, 1.958927896e-06)
    * rec709_to_rec2020;
const vec3 air_ozone_coefficient
    = vec3(8.304280072e-07, 1.314911970e-06, 5.440679729e-08)
    * rec709_to_rec2020;
const mat3 air_extinction_coefficients = mat3(
    air_rayleigh_coefficient,
    air_mie_coefficient,
    air_ozone_coefficient
);

float get_uv_from_unit_range(float values, const int res) {
    return values * (1.0 - 1.0 / float(res)) + (0.5 / float(res));
}

vec2 intersect_sphere(float mu, float r, float sphere_radius) {
    float discriminant = r * r * (mu * mu - 1.0) + sqr(sphere_radius);
    if (discriminant < 0.0) {
        return vec2(-1.0);
    }
    discriminant = sqrt(discriminant);
    return -r * mu + vec2(-discriminant, discriminant);
}

vec2 intersect_sphere(vec3 ray_origin, vec3 ray_dir, float sphere_radius) {
    float b = dot(ray_origin, ray_dir);
    float discriminant
        = sqr(b) - dot(ray_origin, ray_origin) + sqr(sphere_radius);
    if (discriminant < 0.0) {
        return vec2(-1.0);
    }
    discriminant = sqrt(discriminant);
    return -b + vec2(-discriminant, discriminant);
}

vec2 intersect_spherical_shell(
    vec3 ray_origin,
    vec3 ray_dir,
    float inner_sphere_radius,
    float outer_sphere_radius
) {
    vec2 inner_sphere_dists
        = intersect_sphere(ray_origin, ray_dir, inner_sphere_radius);
    vec2 outer_sphere_dists
        = intersect_sphere(ray_origin, ray_dir, outer_sphere_radius);

    bool inner_sphere_intersected = inner_sphere_dists.y >= 0.0;
    bool outer_sphere_intersected = outer_sphere_dists.y >= 0.0;

    if (!outer_sphere_intersected) {
        return vec2(-1.0);
    }

    vec2 dists;
    dists.x = inner_sphere_intersected && inner_sphere_dists.x < 0.0
        ? inner_sphere_dists.y
        : max0(outer_sphere_dists.x);
    dists.y = inner_sphere_intersected && inner_sphere_dists.x > 0.0
        ? inner_sphere_dists.x
        : outer_sphere_dists.y;

    return dists;
}

vec3 atmosphere_mie_phase_sun(float nu) {
    float r = nvidia_phase_area(nu, 0.85, 1.0, sun_angular_radius);
    float g = nvidia_phase_area(nu, 0.86, 1.0, sun_angular_radius);
    float b = nvidia_phase_area(nu, 0.87, 1.0, sun_angular_radius);
    return vec3(r, g, b) * 0.2;
}

float get_blue_hour(vec3 sun_dir) {
    return linear_step(0.05, 1.0, exp(-190.0 * sqr(sun_dir.y + 0.09604)));
}

vec3 atmosphere_post_processing(vec3 atmosphere, vec3 sun_dir) {
    float saturation_boost_amount = 0.10 + 0.20 * get_blue_hour(sun_dir);
    return mix(
        vec3(dot(atmosphere, luminance_weights_rec2020)),
        atmosphere,
        1.0 + saturation_boost_amount
    );
}

float get_sun_exposure(vec3 sun_dir) {
    return 7.0 * (1.0 + 40.0 * get_blue_hour(sun_dir));
}

vec3 get_sun_tint(vec3 sun_dir) {
    vec3 morning_evening_tint = vec3(1.05, 0.84, 0.93) * 1.2;
    morning_evening_tint = mix(
        vec3(1.0),
        morning_evening_tint,
        sqr(pulse(sun_dir.y, 0.17, 0.40))
    );

    vec3 blue_hour_tint
        = mix(vec3(1.0), vec3(0.95, 0.80, 1.0), get_blue_hour(sun_dir));

    return morning_evening_tint * blue_hour_tint;
}

vec3 get_sun_color(vec3 sun_dir) {
    return get_sun_exposure(sun_dir) * get_sun_tint(sun_dir);
}

vec3 atmosphere_scattering_uv(float nu, float mu, float mu_s) {
    float half_range_nu = sqrt((1.0 - mu * mu) * (1.0 - mu_s * mu_s));
    float nu_min = mu * mu_s - half_range_nu;
    float nu_max = mu * mu_s + half_range_nu;

    float u_nu
        = (nu_min == nu_max) ? nu_min : (nu - nu_min) / (nu_max - nu_min);
    u_nu = get_uv_from_unit_range(u_nu, scattering_res.x);

    if (mu > 0.0) {
        mu *= sqrt(sqrt(mu));
    }

    const float r = planet_radius;
    const float H
        = sqrt(atmosphere_outer_radius_sq - atmosphere_inner_radius_sq);
    const float rho = sqrt(
        max(planet_radius * planet_radius - atmosphere_inner_radius_sq, 0.0)
    );

    float rmu = r * mu;
    float discriminant = rmu * rmu - r * r + atmosphere_inner_radius_sq;

    float u_mu;
    if (mu < 0.0 && discriminant >= 0.0) {
        float d = -rmu - sqrt(max0(discriminant));
        float d_min = r - atmosphere_inner_radius;
        float d_max = rho;

        u_mu = d_max == d_min ? 0.0 : (d - d_min) / (d_max - d_min);
        u_mu = get_uv_from_unit_range(u_mu, scattering_res.y / 2);
        u_mu = 0.5 - 0.5 * u_mu;
    } else {
        float d = -rmu + sqrt(discriminant + H * H);
        float d_min = atmosphere_outer_radius - r;
        float d_max = rho + H;

        u_mu = (d - d_min) / (d_max - d_min);
        u_mu = get_uv_from_unit_range(u_mu, scattering_res.y / 2);
        u_mu = 0.5 + 0.5 * u_mu;
    }

    float d = intersect_sphere(
                  mu_s, atmosphere_inner_radius, atmosphere_outer_radius
    )
                  .y;
    float d_min = atmosphere_thickness;
    float d_max = H;
    float a = (d - d_min) / (d_max - d_min);

    float D = intersect_sphere(
                  min_mu_s, atmosphere_inner_radius, atmosphere_outer_radius
    )
                  .y;
    float A = (D - d_min) / (d_max - d_min);

    float u_mu_s = get_uv_from_unit_range(
        max0(1.0 - a / A) / (1.0 + a), scattering_res.z
    );

    return vec3(u_nu, u_mu, u_mu_s);
}

vec3 atmosphere_scattering(vec3 ray_dir, vec3 sun_color, vec3 sun_dir) {
    float nu = dot(ray_dir, sun_dir);
    float mu = ray_dir.y;
    float mu_s = sun_dir.y;

    float horizon_mu = mix(-0.01, 0.03, smoothstep(-0.05, 0.1, mu_s));
    mu = max(mu, horizon_mu);

    vec3 uv = atmosphere_scattering_uv(nu, mu, mu_s);

    uv.x *= 0.5;
    vec3 scattering = texture(scatteringLut, uv).rgb;

    uv.x += 0.5;
    scattering
        += texture(scatteringLut, uv).rgb * atmosphere_mie_phase_sun(nu);

    return atmosphere_post_processing(scattering * sun_color, sun_dir);
}

float chapman_function_approx(float x, float cos_theta) {
    float c = sqrt(0.5 * PI * x);

    if (cos_theta >= 0.0) {
        return c / ((c - 1.0) * cos_theta + 1.0);
    } else {
        float sin_theta = sqrt(clamp01(1.0 - sqr(cos_theta)));
        return c / ((c - 1.0) * cos_theta - 1.0)
            + 2.0 * c * exp(x - x * sin_theta) * sqrt(sin_theta);
    }
}

vec3 atmosphere_transmittance(float mu, float r) {
    if (intersect_sphere(mu, max(r, planet_radius + 10.0), planet_radius).x
        >= 0.0) {
        return vec3(0.0);
    }

    const vec2 rcp_scale_heights = 1.0 / air_scale_heights;
    const vec2 scaled_planet_radius = planet_radius * rcp_scale_heights;
    vec2 density = exp(r * -rcp_scale_heights + scaled_planet_radius);

    vec2 airmass = air_scale_heights * density;
    airmass.x *= chapman_function_approx(r * rcp_scale_heights.x, mu);
    airmass.y *= chapman_function_approx(r * rcp_scale_heights.y, mu);

    return clamp01(exp(-air_extinction_coefficients * airmass.xyx));
}

vec3 atmosphere_transmittance(vec3 ray_origin, vec3 ray_dir) {
    float r_sq = dot(ray_origin, ray_origin);
    float rcp_r = inversesqrt(r_sq);
    float mu = dot(ray_origin, ray_dir) * rcp_r;
    float r = r_sq * rcp_r;

    return atmosphere_transmittance(mu, r);
}

vec3 draw_sun(vec3 ray_dir, vec3 sun_dir, vec3 sun_color) {
    const float sun_luminance = 1.0 / (TAU * (1.0 - cos(sun_angular_radius)));
    const vec3 alpha = vec3(0.429, 0.522, 0.614);

    float nu = dot(ray_dir, sun_dir);
    float center_to_edge
        = max0(sun_angular_radius - acos(clamp(nu, -1.0, 1.0)));
    vec3 limb_darkening
        = pow(vec3(1.0 - sqr(1.0 - center_to_edge)), 0.5 * alpha);

    return sun_luminance * sun_color * step(0.0, center_to_edge)
        * limb_darkening;
}

#endif
