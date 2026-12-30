#ifndef SDF_GLSL
#define SDF_GLSL

// Signed distance functions: the distance from p to the shape's edge, negative inside.
// All shapes are centered on (0,0), so move one with sdCircle(p - position, radius).

// ---- 2D shapes ----

float sdCircle(vec2 p, float radius) {
    return length(p) - radius;
}

float sdBox(vec2 p, vec2 halfSize) {
    vec2 d = abs(p) - halfSize;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0);
}

float sdSegment(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

// ---- 3D shapes ----

float sdSphere(vec3 p, float radius) {
    return length(p) - radius;
}

float sdBox(vec3 p, vec3 halfSize) {
    vec3 d = abs(p) - halfSize;
    return length(max(d, 0.0)) + min(max(d.x, max(d.y, d.z)), 0.0);
}

// Lies flat in the xz plane
float sdTorus(vec3 p, float radius, float thickness) {
    return length(vec2(length(p.xz) - radius, p.y)) - thickness;
}

float sdPlane(vec3 p, float height) {
    return p.y - height;
}

// ---- Combining ----

float opUnion(float a, float b) {
    return min(a, b);
}

float opIntersect(float a, float b) {
    return max(a, b);
}

// a with b cut out of it
float opSubtract(float a, float b) {
    return max(a, -b);
}

// Union that melts the shapes together. A bigger k blends over a longer distance, and k must be > 0.
float opSmoothUnion(float a, float b, float k) {
    float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0);
    return mix(b, a, h) - k * h * (1.0 - h);
}

// Rounds the corners of any shape
float opRound(float d, float radius) {
    return d - radius;
}

// Turns a shape into its outline
float opOutline(float d, float thickness) {
    return abs(d) - thickness;
}

// ---- Space ----

mat2 rotate2d(float angle) {
    float s = sin(angle), c = cos(angle);
    return mat2(c, s, -s, c);
}

// Endless copies, one per cell
vec2 opRepeat(vec2 p, vec2 cell) {
    return p - cell * round(p / cell);
}

vec3 opRepeat(vec3 p, vec3 cell) {
    return p - cell * round(p / cell);
}

// ---- Drawing ----

// 1 inside the shape, 0 outside, with a smooth edge. Pass pixelSize() as the softness.
float fill(float d, float softness) {
    return 1.0 - smoothstep(-softness, softness, d);
}

#endif
