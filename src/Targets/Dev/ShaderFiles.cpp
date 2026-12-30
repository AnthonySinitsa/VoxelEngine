#include "Graphics/ShaderFiles.h"

// std
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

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

namespace fs = std::filesystem;

template <typename Container>
static Container readFile(const std::string& path) {
    std::ifstream file{ENGINE_DIR + path, std::ios::binary};
    if (!file) throw std::runtime_error("failed to open file: " ENGINE_DIR + path);
    return Container{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

bool isInstalledBuild() {
    return false;
}

std::string readShaderSource(const std::string& path) {
    return readFile<std::string>(path);
}

std::vector<char> readShaderBinary(const std::string& path) {
    return readFile<std::vector<char>>(path);
}

std::vector<std::string> listScreensavers(bool includeUncompiled) {
    std::vector<std::string> names;

    const fs::path folder = ENGINE_DIR "shaders/screensavers";
    if (!fs::is_directory(folder)) return names;

    for (const auto& file : fs::directory_iterator{folder}) {
        if (file.path().extension() != ".frag") continue;
        if (includeUncompiled || fs::exists(file.path().string() + ".spv")) {
            names.push_back(file.path().stem().string());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

fs::file_time_type shaderSourceTime(const std::string& path) {
    fs::file_time_type newest = fs::last_write_time(ENGINE_DIR + path);
    for (const auto& file : fs::directory_iterator{ENGINE_DIR "shaders/lib"}) {
        newest = std::max(newest, file.last_write_time());
    }
    return newest;
}

fs::file_time_type shaderBinaryTime(const std::string& path) {
    return fs::last_write_time(ENGINE_DIR + path + ".spv");
}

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
