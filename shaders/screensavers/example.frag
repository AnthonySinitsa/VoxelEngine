#version 450
#extension GL_GOOGLE_include_directive : require
#include "screensaver.glsl"
#include "sdf.glsl"
#include "color.glsl"

PARAMS {
    float speed;  // 0.4 [0, 2]
    float size;   // 0.16 [0.02, 0.5]
    float blend;  // 0.35 [0.01, 1]
    int count;    // 5 [1, 12]
    vec3 tint;    // 1.0 0.9 0.8
};

// A few circles drifting around and melting into each other
void main() {
    vec2 p = screenPos();
    float t = time * speed + seed * 100.0;

    float d = 1e3;
    for (int i = 0; i < count; i++) {
        float phase = float(i) * 2.4;
        vec2 center = vec2(1.3 * sin(t * 0.7 + phase), 0.7 * cos(t + phase * 1.7));
        d = opSmoothUnion(d, sdCircle(p - center, size), blend);
    }

    vec3 color = rainbow(length(p) * 0.3 + t * 0.1) * tint;
    float outline = fill(opOutline(d, 0.004), pixelSize());
    float glow = 0.15 * exp(-8.0 * abs(d));

    outColor = vec4(dither(tonemap(color * (outline + glow)), gl_FragCoord.xy), 1.0);
}
