#ifndef COLOR_GLSL
#define COLOR_GLSL

#include "noise.glsl"

// Smooth looping palettes: a + b * cos(2 pi (c * t + d)). t from 0 to 1 is one loop if c is whole.
// https://iquilezles.org/articles/palettes/
vec3 palette(float t, vec3 a, vec3 b, vec3 c, vec3 d) {
    return a + b * cos(6.2831853 * (c * t + d));
}

// Ready-made rainbow
vec3 rainbow(float t) {
    return palette(t, vec3(0.5), vec3(0.5), vec3(1.0), vec3(0.0, 0.33, 0.67));
}

// For colors that were picked by eye: hex codes, color pickers, Shadertoy output
vec3 srgbToLinear(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

// Squeezes bright values into 0 to 1 without harsh clipping, good for glows (ACES curve)
vec3 tonemap(vec3 c) {
    return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
}

// Tiny noise that hides the bands in dark gradients. Pure black stays pure black.
vec3 dither(vec3 c, vec2 pixel) {
    vec3 noisy = c * (1.0 + (hash(pixel) - 0.5) * 0.06);
    return max(noisy, 0.0);
}

#endif
