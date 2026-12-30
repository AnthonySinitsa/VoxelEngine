#ifndef SCREENSAVER_GLSL
#define SCREENSAVER_GLSL

// Include this first in every screensaver. It has the inputs the engine provides, the output
// color, and the PARAMS macro.

// Must match FrameInputs in src/Scenes/Shader/ShaderScene.cpp
layout(push_constant) uniform FrameInputs {
    vec2 resolution;     // this monitor, in pixels
    vec2 desktopOffset;  // where this monitor starts on the desktop, in pixels
    vec2 desktopSize;    // all monitors together, in pixels
    float time;          // seconds since the start
    float seed;          // random number from 0 to 1, different on every run
};

// Write linear light here, not sRGB: the GPU converts to sRGB for the screen.
// For colors from a color picker or Shadertoy, see srgbToLinear() in color.glsl.
layout(location = 0) out vec4 outColor;

// Your own parameters. The engine reads this block and makes a slider for each one:
//
//   PARAMS {
//       float speed;  // 0.5 [0, 2]       default and slider range
//       int count;    // 5 [1, 20]
//       vec3 tint;    // 1.0 0.4 0.1      vec3 and vec4 without a range get a color picker
//   };
//
// Then just use speed, count and tint. One parameter per line.
#define PARAMS layout(set = 0, binding = 0, std140) uniform Params

// This pixel's position: (0,0) in the middle of the desktop, y up, from -1 at the bottom to 1 at
// the top. x goes as far as the shape of the desktop needs, so circles stay round.
vec2 screenPos() {
    vec2 pixel = gl_FragCoord.xy + desktopOffset;
    vec2 p = (2.0 * pixel - desktopSize) / desktopSize.y;
    return vec2(p.x, -p.y);
}

// The size of one pixel in screenPos() units, for smooth edges
float pixelSize() {
    return 2.0 / desktopSize.y;
}

#endif
