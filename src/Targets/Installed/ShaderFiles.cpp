#include "Graphics/ShaderFiles.h"

#include "EmbeddedFiles.h"

// std
#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace vge {

static const EmbeddedFile& findFile(const std::string& path) {
    for (size_t i = 0; i < EMBEDDED_FILE_COUNT; i++) {
        if (EMBEDDED_FILES[i].path == path) return EMBEDDED_FILES[i];
    }
    throw std::runtime_error("not built into this program: " + path);
}

bool isInstalledBuild() {
    return true;
}

std::string readShaderSource(const std::string& path) {
    const EmbeddedFile& file = findFile(path);
    return {file.data, file.data + file.size};
}

std::vector<char> readShaderBinary(const std::string& path) {
    const EmbeddedFile& file = findFile(path);
    return {file.data, file.data + file.size};
}

std::vector<std::string> listScreensavers(bool) {
    constexpr std::string_view FOLDER = "shaders/screensavers/";
    constexpr std::string_view EXTENSION = ".frag";

    std::vector<std::string> names;
    for (size_t i = 0; i < EMBEDDED_FILE_COUNT; i++) {
        std::string_view path = EMBEDDED_FILES[i].path;
        if (!path.starts_with(FOLDER) || !path.ends_with(EXTENSION)) continue;
        path.remove_prefix(FOLDER.size());
        path.remove_suffix(EXTENSION.size());
        names.emplace_back(path);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::string compileShader(const std::string&) {
    return "an installed build can't compile shaders";
}

std::filesystem::file_time_type shaderSourceTime(const std::string&) {
    return std::filesystem::file_time_type::min();
}

std::filesystem::file_time_type shaderBinaryTime(const std::string&) {
    return std::filesystem::file_time_type::min();
}

}  // namespace vge
