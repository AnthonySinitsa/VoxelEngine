#version 450

// One triangle big enough to cover the whole screen: corners (-1,-1), (3,-1) and (-1,3).
// The corners come from the vertex number, so no vertex buffer is needed.
void main() {
    vec2 corner = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}
