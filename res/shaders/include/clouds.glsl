#ifndef INCLUDE_CLOUDS
#define INCLUDE_CLOUDS

#include "atmosphere.glsl"
#include "math.glsl"
#include "phase_functions.glsl"

#define CLOUDS_CUMULUS_ALTITUDE         1200.0
#define CLOUDS_CUMULUS_THICKNESS        1.0
#define CLOUDS_CUMULUS_DENSITY          1.0
#define CLOUDS_CUMULUS_COVERAGE         1.0
#define CLOUDS_CUMULUS_SIZE             1.0
#define CLOUDS_CUMULUS_DETAIL_STRENGTH  1.0
#define CLOUDS_CUMULUS_WIND_SPEED       25.0
#define CLOUDS_CUMULUS_WIND_ANGLE       30.0
#define CLOUDS_CUMULUS_PRIMARY_STEPS_H  40
#define CLOUDS_CUMULUS_PRIMARY_STEPS_Z  24
#define CLOUDS_CUMULUS_LIGHTING_STEPS   6
#define CLOUDS_CUMULUS_AMBIENT_STEPS    2
#define CLOUDS_AERIAL_PERSPECTIVE_BOOST 1

struct Weather {
    float temperature;
    float humidity;
    float wind;
};

struct CloudsParameters {
    vec2 l0_coverage;
    vec2 l0_detail_weights;
    vec2 l0_edge_sharpening;
    float l0_altitude_scale;
    float l0_cumulus_stratus_blend;
    float l0_extinction_coeff;
    float l0_scattering_coeff;
};

struct CloudsResult {
    vec3 scattering;
    float transmittance;
    float apparent_distance;
};

uniform sampler3D worleyBubbly;
uniform sampler3D worleySwirley;
uniform sampler2D cloudsNoise;
uniform Weather weather;
uniform vec2 cloudsOffset;
uniform float time;

const CloudsResult clouds_not_hit = CloudsResult(vec3(0.0), 1.0, 1e6);

const float clouds_cumulus_radius = planet_radius + CLOUDS_CUMULUS_ALTITUDE;
const float clouds_cumulus_thickness
    = CLOUDS_CUMULUS_ALTITUDE * CLOUDS_CUMULUS_THICKNESS;
const float clouds_cumulus_top_radius
    = clouds_cumulus_radius + clouds_cumulus_thickness;

CloudsParameters clouds_params;

float clouds_l0_cumulus_stratus_blend() {
    float temperature_weight
        = dampen(linear_step(0.5, 1.0, 1.0 - weather.temperature));
    float wind_weight = dampen(1.0 - weather.wind);

    return clamp01(temperature_weight * wind_weight);
}

vec2 clouds_l0_coverage(float cumulus_stratus_blend) {
    float temperature_weight
        = 1.0 - 0.15 * linear_step(0.6, 1.0, weather.temperature);
    float humidity_weight
        = 0.4 * weather.humidity + 0.5 * sqr(weather.humidity);
    float stratus_sheet = sqr(cumulus_stratus_blend);
    vec2 local_variation = vec2(-0.1, 1.0) * (0.1 + 0.1 * weather.wind);

    return clamp01(
               temperature_weight * humidity_weight + local_variation
               + 0.3 * stratus_sheet
           )
        * CLOUDS_CUMULUS_COVERAGE;
}

vec2 clouds_l0_detail_weights(float cumulus_stratus_blend) {
    float wind_torn_factor
        = linear_step(0.66, 0.9, weather.wind) * (1.0 - cumulus_stratus_blend);

    return mix(vec2(0.33, 0.40) * (1.0 + 0.5 * wind_torn_factor),
               vec2(0.07, 0.10),
               vec2(sqr(cumulus_stratus_blend), cumulus_stratus_blend))
        * CLOUDS_CUMULUS_DETAIL_STRENGTH;
}

vec2 clouds_l0_edge_sharpening(float cumulus_stratus_blend) {
    return mix(vec2(3.0, 12.0), vec2(2.0, 7.0), sqr(cumulus_stratus_blend));
}

float clouds_l0_altitude_scale(vec2 coverage) {
    float dynamic_thickness
        = mix(0.5, 1.0, smoothstep(0.4, 0.6, dot(coverage, vec2(0.25, 0.75))));
    return 0.8 / (dynamic_thickness * clouds_cumulus_thickness);
}

void init_clouds(vec3 sun_dir) {
    CloudsParameters params;

    params.l0_cumulus_stratus_blend = clouds_l0_cumulus_stratus_blend();
    params.l0_coverage = clouds_l0_coverage(params.l0_cumulus_stratus_blend);
    params.l0_detail_weights
        = clouds_l0_detail_weights(params.l0_cumulus_stratus_blend);
    params.l0_edge_sharpening
        = clouds_l0_edge_sharpening(params.l0_cumulus_stratus_blend);
    params.l0_altitude_scale = clouds_l0_altitude_scale(params.l0_coverage);

    params.l0_extinction_coeff
        = mix(0.05, 0.1, smoothstep(0.0, 0.3, abs(sun_dir.y)))
        * CLOUDS_CUMULUS_DENSITY;
    params.l0_extinction_coeff *= 1.0
        - 0.4
            * linear_step(
                0.8,
                1.0,
                params.l0_coverage.y
                    - params.l0_coverage.y * params.l0_cumulus_stratus_blend
            );
    params.l0_extinction_coeff *= 1.0 - 0.5 * params.l0_cumulus_stratus_blend;
    params.l0_scattering_coeff = params.l0_extinction_coeff;

    clouds_params = params;
}

vec2 clouds_wind_offset(float t) {
    const float wind_angle = CLOUDS_CUMULUS_WIND_ANGLE * DEG;
    const vec2 wind_velocity
        = CLOUDS_CUMULUS_WIND_SPEED * vec2(cos(wind_angle), sin(wind_angle));

    return wind_velocity * t;
}

vec2 clouds_wind_offset() { return clouds_wind_offset(time); }

vec3 clouds_local_position(vec3 pos) {
    return vec3(pos.x, pos.y - planet_radius, pos.z);
}

float clouds_phase_single(float cos_theta) {
    float forwards_a = klein_nishina_phase(cos_theta, 2600.0);
    float forwards_b = henyey_greenstein_phase(cos_theta, 0.8);

    return 0.8 * max(forwards_a, forwards_b)
        + 0.2 * henyey_greenstein_phase(cos_theta, -0.2);
}

float clouds_phase_multi(float cos_theta, vec3 g) {
    return 0.65 * henyey_greenstein_phase(cos_theta, g.x)
        + 0.10 * henyey_greenstein_phase(cos_theta, g.y)
        + 0.25 * henyey_greenstein_phase(cos_theta, -g.z);
}

float clouds_powder_effect(float density, float cos_theta) {
    float powder = PI * density / (density + 0.15);
    powder = mix(powder, 1.0, 0.8 * sqr(cos_theta * 0.5 + 0.5));

    return powder;
}

vec3 clouds_aerial_perspective(
    vec3 clouds_scattering,
    float clouds_transmittance,
    vec3 ray_origin,
    vec3 ray_end,
    vec3 ray_dir,
    vec3 clear_sky
) {
    vec3 air_transmittance;

    ray_end
        = mix(ray_origin, ray_end, float(1 << CLOUDS_AERIAL_PERSPECTIVE_BOOST));

    if (length_squared(ray_origin) < length_squared(ray_end)) {
        vec3 trans_0 = atmosphere_transmittance(ray_origin, ray_dir);
        vec3 trans_1 = atmosphere_transmittance(ray_end, ray_dir);

        air_transmittance = clamp01(trans_0 / trans_1);
    } else {
        vec3 trans_0 = atmosphere_transmittance(ray_origin, -ray_dir);
        vec3 trans_1 = atmosphere_transmittance(ray_end, -ray_dir);

        air_transmittance = clamp01(trans_1 / trans_0);
    }

    return mix(
        (1.0 - clouds_transmittance) * clear_sky,
        clouds_scattering,
        air_transmittance
    );
}

float clouds_cumulus_local_coverage(vec2 pos) {
    pos += cloudsOffset + clouds_wind_offset();

    vec2 p1 = (0.000002 / CLOUDS_CUMULUS_SIZE) * pos;
    vec2 p2 = (0.000027 / CLOUDS_CUMULUS_SIZE) * pos;
    vec2 noise = vec2(texture(cloudsNoise, p1).x, texture(cloudsNoise, p2).w);

    float coverage_cu = 0.0, coverage_st = 0.0;

    if (clouds_params.l0_cumulus_stratus_blend < 1.0 - 1e-6) {
        coverage_cu = mix(
            clouds_params.l0_coverage.x, clouds_params.l0_coverage.y, noise.x
        );
        coverage_cu = linear_step(1.0 - coverage_cu, 1.0, noise.y);
    }

    if (clouds_params.l0_cumulus_stratus_blend > 1e-6) {
        coverage_st = cubic_smooth(linear_step(
            0.9 - clouds_params.l0_coverage.x,
            1.0,
            2.0 * noise.x * clouds_params.l0_coverage.y
        ));
        coverage_st = 0.5 * coverage_st
            + 1.0 * coverage_st * linear_step(0.3, 0.6, noise.y);
        coverage_st = coverage_st / (coverage_st + 1.0);
    }

    return mix(coverage_cu, coverage_st, clouds_params.l0_cumulus_stratus_blend);
}

float clouds_cumulus_altitude_shaping(float density, float altitude_fraction) {
    if (clouds_params.l0_cumulus_stratus_blend > 1e-6) {
        density = mix(
            density,
            clamp01(
                density
                * dampen(
                    clamp01(2.0 * altitude_fraction)
                    * linear_step(0.0, 0.1, altitude_fraction)
                    * linear_step(0.0, 0.6, 1.0 - altitude_fraction)
                )
            ),
            clouds_params.l0_cumulus_stratus_blend
        );
    }

    density -= smoothstep(0.2, 1.0, altitude_fraction)
        * (0.6 - 0.3 * clouds_params.l0_cumulus_stratus_blend);

    density *= smoothstep(0.0, 0.2, altitude_fraction);

    return density;
}

float clouds_cumulus_density(vec3 pos) {
    float r = length(pos);

    if (r < clouds_cumulus_radius || r > clouds_cumulus_top_radius) {
        return 0.0;
    }

    float density = clouds_cumulus_local_coverage(pos.xz);

    float altitude_fraction
        = (r - clouds_cumulus_radius) * clouds_params.l0_altitude_scale;

    density = clouds_cumulus_altitude_shaping(density, altitude_fraction);

    if (density < 1e-6) {
        return 0.0;
    }

    vec3 wind = vec3(clouds_wind_offset(), 0.0).xzy;

    vec3 local_pos = clouds_local_position(pos);
    local_pos.xz += cloudsOffset + wind.xz;

    float worley_0
        = texture(worleyBubbly, (local_pos + 0.2 * wind) * 0.0009).x;
    float worley_1
        = texture(worleySwirley, (local_pos + 0.4 * wind) * 0.005).x;

    float detail_fade = 0.20 * smoothstep(0.85, 1.0, 1.0 - altitude_fraction)
        - 0.35 * smoothstep(0.05, 0.5, altitude_fraction) + 0.6;

    density -= clouds_params.l0_detail_weights.x * sqr(worley_0)
        * dampen(clamp01(1.0 - density));
    density -= clouds_params.l0_detail_weights.y * sqr(worley_1)
        * dampen(clamp01(1.0 - density)) * detail_fade;

    density = max0(density);
    density = lift(
        density,
        mix(clouds_params.l0_edge_sharpening.x,
            clouds_params.l0_edge_sharpening.y,
            altitude_fraction)
    );
    density *= 0.1 + 0.9 * smoothstep(0.2, 0.7, altitude_fraction);

    return density;
}

float clouds_cumulus_optical_depth(
    vec3 ray_origin,
    vec3 ray_dir,
    float dither,
    const int step_count
) {
    const float step_growth = 2.0;

    float step_length = 0.1 * clouds_cumulus_thickness / float(step_count);

    vec3 ray_pos = ray_origin;
    vec4 ray_step = vec4(ray_dir, 1.0) * step_length;

    float optical_depth = 0.0;

    for (int i = 0; i < step_count; ++i, ray_pos += ray_step.xyz) {
        ray_step *= step_growth;
        optical_depth += clouds_cumulus_density(ray_pos + ray_step.xyz * dither)
            * ray_step.w;
    }

    return optical_depth;
}

vec2 clouds_cumulus_scattering(
    float density,
    float light_optical_depth,
    float sky_optical_depth,
    float ground_optical_depth,
    float step_transmittance,
    float cos_theta,
    float bounced_light
) {
    vec2 scattering = vec2(0.0);

    float scatter_amount = clouds_params.l0_scattering_coeff;
    float extinct_amount = clouds_params.l0_extinction_coeff;

    float scattering_integral_times_density
        = (1.0 - step_transmittance) / clouds_params.l0_extinction_coeff;

    float powder_effect = clouds_powder_effect(
        density + density * clouds_params.l0_cumulus_stratus_blend, cos_theta
    );
    float scattering_falloff = 0.55
        * mix(lift(clamp01(clouds_params.l0_scattering_coeff / 0.1), 0.33),
              1.0,
              cos_theta * 0.5 + 0.5);

    float phase = clouds_phase_single(cos_theta);
    vec3 phase_g = pow(vec3(0.6, 0.9, 0.3), vec3(1.0 + light_optical_depth));

    for (int i = 0; i < 8; ++i) {
        scattering.x += scatter_amount
            * exp(-extinct_amount * light_optical_depth) * phase;
        scattering.x += scatter_amount
            * exp(-extinct_amount * ground_optical_depth) * isotropic_phase
            * bounced_light;
        scattering.y += scatter_amount
            * exp(-extinct_amount * sky_optical_depth) * isotropic_phase;

        scatter_amount *= scattering_falloff * powder_effect;
        extinct_amount *= 0.4;
        phase_g *= 0.8;

        powder_effect = mix(powder_effect, sqrt(powder_effect), 0.5);

        phase = clouds_phase_multi(cos_theta, phase_g);
    }

    return scattering * scattering_integral_times_density;
}

CloudsResult draw_cumulus_clouds(
    vec3 air_viewer_pos,
    vec3 ray_dir,
    vec3 clear_sky,
    vec3 sun_dir,
    vec3 sun_color,
    vec3 sky_color,
    float dither
) {
    const int primary_steps_horizon = CLOUDS_CUMULUS_PRIMARY_STEPS_H;
    const int primary_steps_zenith = CLOUDS_CUMULUS_PRIMARY_STEPS_Z;
    const int lighting_steps = CLOUDS_CUMULUS_LIGHTING_STEPS;
    const int ambient_steps = CLOUDS_CUMULUS_AMBIENT_STEPS;
    const float max_ray_length = 2e4;
    const float min_transmittance = 0.075;
    const float planet_albedo = 0.4;
    const vec3 sky_dir = vec3(0.0, 1.0, 0.0);

    if (clouds_params.l0_coverage.y < 1e-6) {
        return clouds_not_hit;
    }

    int primary_steps = int(mix(
        float(primary_steps_horizon), float(primary_steps_zenith), abs(ray_dir.y)
    ));

    float r = length(air_viewer_pos);

    vec2 dists = intersect_spherical_shell(
        air_viewer_pos, ray_dir, clouds_cumulus_radius, clouds_cumulus_top_radius
    );
    bool planet_intersected
        = intersect_sphere(air_viewer_pos, ray_dir, min(r - 10.0, planet_radius))
              .y
        >= 0.0;

    if (dists.y < 0.0 || planet_intersected && r < clouds_cumulus_radius) {
        return clouds_not_hit;
    }

    float ray_length = clamp(dists.y - dists.x, 0.0, max_ray_length);
    float step_length = ray_length / float(primary_steps);

    vec3 ray_step = ray_dir * step_length;
    vec3 ray_origin
        = air_viewer_pos + ray_dir * (dists.x + step_length * dither);

    vec2 scattering = vec2(0.0);
    float transmittance = 1.0;

    float distance_sum = 0.0;
    float distance_weight_sum = 0.0;

    float cos_theta = dot(ray_dir, sun_dir);
    float bounced_light = planet_albedo * sun_dir.y * RCP_PI;

    for (int i = 0; i < primary_steps; ++i) {
        if (transmittance < min_transmittance) {
            break;
        }

        vec3 ray_pos = ray_origin + ray_step * float(i);

        float altitude_fraction = (length(ray_pos) - clouds_cumulus_radius)
            / clouds_cumulus_thickness;

        float density = clouds_cumulus_density(ray_pos);

        if (density < 1e-6) {
            continue;
        }

        float distance_to_sample = distance(ray_origin, ray_pos);
        density *= smoothstep(1.0, 0.95, distance_to_sample / max_ray_length);

        float step_optical_depth
            = density * clouds_params.l0_extinction_coeff * step_length;
        float step_transmittance = exp(-step_optical_depth);

        vec2 hash = hash2(fract(clouds_local_position(ray_pos)));

        float light_optical_depth = clouds_cumulus_optical_depth(
            ray_pos, sun_dir, hash.x, lighting_steps
        );
        float sky_optical_depth = clouds_cumulus_optical_depth(
            ray_pos, sky_dir, hash.y, ambient_steps
        );
        float ground_optical_depth
            = mix(density, 1.0, clamp01(altitude_fraction * 2.0 - 1.0))
            * altitude_fraction * clouds_cumulus_thickness;

        scattering += clouds_cumulus_scattering(
                          density,
                          light_optical_depth,
                          sky_optical_depth,
                          ground_optical_depth,
                          step_transmittance,
                          cos_theta,
                          bounced_light
                      )
            * transmittance;

        transmittance *= step_transmittance;

        distance_sum += distance_to_sample * density;
        distance_weight_sum += density;
    }

    vec3 light_color
        = sunlight_color * atmosphere_transmittance(ray_origin, sun_dir);
    light_color = atmosphere_post_processing(light_color, sun_dir);
    light_color *= sun_color;

    float clouds_transmittance
        = linear_step(min_transmittance, 1.0, transmittance);

    vec3 clouds_scattering
        = scattering.x * light_color + scattering.y * sky_color;
    clouds_scattering = clouds_aerial_perspective(
        clouds_scattering,
        clouds_transmittance,
        air_viewer_pos,
        ray_origin,
        ray_dir,
        clear_sky
    );

    float apparent_distance = (distance_weight_sum == 0.0)
        ? 1e6
        : (distance_sum / distance_weight_sum)
            + distance(air_viewer_pos, ray_origin);

    return CloudsResult(
        clouds_scattering, clouds_transmittance, apparent_distance
    );
}

#endif
