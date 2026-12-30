#pragma once

#include <string>

namespace vge {

// Compiles a GLSL file to <path>.spv while the engine is running, the same way the build does.
// The path is relative to the project root. Returns the compiler's errors, empty if it worked.
// On an error the existing .spv is left as it was.
std::string compileShader(const std::string& path);

}  // namespace vge
