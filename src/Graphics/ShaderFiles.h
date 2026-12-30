#pragma once

#include <filesystem>
#include <string>
#include <vector>

// Where shaders come from. There are two versions of these functions, and CMake picks one:
//   src/Targets/Dev        VgeEngine: reads the files in the repo, and can compile them again
//   src/Targets/Installed  vge: the files are built into the program, so it works from anywhere
//
// Paths are relative to the project root, e.g. "shaders/screensavers/example.frag". Reading a file
// that doesn't exist throws std::runtime_error.

namespace vge {

// True for vge, where the shaders can't change
bool isInstalledBuild();

// The GLSL text
std::string readShaderSource(const std::string& path);

// The compiled SPIR-V. Pass the path including ".spv".
std::vector<char> readShaderBinary(const std::string& path);

// The names of all shaders in shaders/screensavers/, sorted
std::vector<std::string> listScreensavers(bool includeUncompiled);

// ---- Hot reload, does nothing useful in an installed build ----

// Compiles a GLSL file to <path>.spv, the same way the build does. Returns the compiler's errors,
// empty if it worked. On an error the existing .spv is left as it was.
std::string compileShader(const std::string& path);

// When the shader or anything in shaders/lib/ was last saved
std::filesystem::file_time_type shaderSourceTime(const std::string& path);

// When the shader was last compiled
std::filesystem::file_time_type shaderBinaryTime(const std::string& path);

}  // namespace vge
