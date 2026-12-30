#include "ShaderCompiler.h"

// std
#include <cstdio>
#include <filesystem>
#include <sstream>

#ifndef ENGINE_DIR
#define ENGINE_DIR "../"
#endif
#ifndef GLSL_VALIDATOR
#define GLSL_VALIDATOR "glslangValidator"
#endif

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace vge {

static std::string quoted(const std::string& text) {
    return "\"" + text + "\"";
}

// The compiler's output has a lot around the errors themselves. Keep "file:line: message" lines.
static std::string cleanErrors(const std::string& output) {
    static const std::string PREFIX = "ERROR: ";
    std::string errors;
    std::istringstream lines{output};
    for (std::string line; std::getline(lines, line);) {
        if (!line.starts_with(PREFIX)) continue;
        if (line.find("compilation terminated") != std::string::npos) continue;
        if (line.find("compilation errors") != std::string::npos) continue;

        line.erase(0, PREFIX.size());
        const std::string root = ENGINE_DIR;
        if (line.starts_with(root)) line.erase(0, root.size());
        errors += line + "\n";
    }
    return errors.empty() ? "shader compiler failed:\n" + output : errors;
}

std::string compileShader(const std::string& path) {
    namespace fs = std::filesystem;
    const std::string source = ENGINE_DIR + path;
    const std::string target = source + ".spv";
    const std::string temporary = source + ".tmp.spv";

    std::string command = quoted(GLSL_VALIDATOR) + " -V " + quoted("-I" ENGINE_DIR "shaders/lib") +
                          " " + quoted(source) + " -o " + quoted(temporary) + " 2>&1";
#ifdef _WIN32
    command = quoted(command);  // cmd.exe strips the outer pair
#endif

    FILE* compiler = popen(command.c_str(), "r");
    if (compiler == nullptr) return "failed to start the shader compiler";

    std::string output;
    char chunk[512];
    while (std::fgets(chunk, sizeof(chunk), compiler) != nullptr) output += chunk;

    std::error_code error;
    if (pclose(compiler) != 0) {
        fs::remove(temporary, error);
        return cleanErrors(output);
    }

    // Renaming swaps the file in one go, so nothing can ever read a half-written shader
    fs::rename(temporary, target, error);
    return error ? "failed to write " + target + ": " + error.message() : "";
}

}  // namespace vge
