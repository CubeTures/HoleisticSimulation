#ifndef INCLUDE_COLOR
#define INCLUDE_COLOR

vec3 tonemap_lottes(vec3 rgb) {
    const vec3 a = vec3(1.5);
    const vec3 d = vec3(0.91);
    const vec3 hdr_max = vec3(8.0);
    const vec3 mid_in = vec3(0.26);
    const vec3 mid_out = vec3(0.32);

    const vec3 b = (-pow(mid_in, a) + pow(hdr_max, a) * mid_out)
        / ((pow(hdr_max, a * d) - pow(mid_in, a * d)) * mid_out);
    const vec3 c = (pow(hdr_max, a * d) * pow(mid_in, a)
                    - pow(hdr_max, a) * pow(mid_in, a * d) * mid_out)
        / ((pow(hdr_max, a * d) - pow(mid_in, a * d)) * mid_out);

    return pow(rgb, a) / (pow(rgb, a * d) * b + c);
}

vec3 srgb_to_linear(vec3 x) {
    return mix(
        x / 12.92,
        pow((x + 0.055) / 1.055, vec3(2.4)),
        step(0.04045, x)
    );
}

vec3 linear_to_srgb(vec3 x) {
    return mix(
        12.92 * x,
        1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055,
        step(0.0031308, x)
    );
}

#endif
