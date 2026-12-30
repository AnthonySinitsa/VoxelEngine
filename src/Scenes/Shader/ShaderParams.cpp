#include "ShaderParams.h"

// std
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace vge {

static size_t alignUp(size_t offset, size_t alignment) {
    return (offset + alignment - 1) / alignment * alignment;
}

// Reads what follows the "//": default value(s), then an optional [min, max]
static bool parseAnnotation(const std::string& text, ShaderParams::Param& param) {
    static const std::string NUMBER = R"(-?(?:\d+\.?\d*|\.\d+))";
    static const std::regex pattern{"\\s*(" + NUMBER + "(?:\\s+" + NUMBER + ")*)" +
                                    "(?:\\s*\\[\\s*(" + NUMBER + ")\\s*,\\s*(" + NUMBER +
                                    ")\\s*\\])?(?:\\s.*)?"};
    std::smatch match;
    if (!std::regex_match(text, match, pattern)) return false;

    std::istringstream numbers{match[1]};
    std::vector<float> values;
    for (std::string number; numbers >> number;) values.push_back(std::stof(number));

    // One value fills every component, otherwise there must be one each
    if (values.size() != 1 && values.size() != static_cast<size_t>(param.components)) return false;
    for (int i = 0; i < param.components; i++) {
        param.defaultValue[i] = values.size() == 1 ? values[0] : values[i];
    }

    if (match[2].matched) {
        param.hasRange = true;
        param.min = std::stof(match[2]);
        param.max = std::stof(match[3]);
        if (param.min >= param.max) return false;
    }
    return true;
}

ShaderParams ShaderParams::parse(const std::string& source, const std::string& filename) {
    static const std::regex blockStart{R"(\s*PARAMS\s*\{\s*(?://.*)?)"};
    static const std::regex blockEnd{R"(\s*\}\s*;.*)"};
    static const std::regex blank{R"(\s*(?://.*)?)"};
    static const std::regex member{R"(\s*(float|int|vec2|vec3|vec4)\s+(\w+)\s*;\s*//(.*))"};

    ShaderParams result;
    std::istringstream lines{source};
    bool inBlock = false;
    int lineNumber = 0;

    for (std::string line; std::getline(lines, line);) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto fail = [&](const std::string& message) {
            throw std::runtime_error(filename + ":" + std::to_string(lineNumber) + ": " + message);
        };

        if (!inBlock) {
            if (std::regex_match(line, blockStart)) {
                inBlock = true;
            } else if (std::regex_match(line, std::regex{R"(\s*PARAMS\b.*)"})) {
                fail("write \"PARAMS {\" on one line, with one parameter per line below it");
            }
            continue;
        }

        if (std::regex_match(line, blockEnd)) return result;
        if (std::regex_match(line, blank)) continue;

        std::smatch match;
        Param param;
        if (!std::regex_match(line, match, member)) {
            fail("expected a parameter like: float speed;  // 0.5 [0, 2]");
        }
        const std::string type = match[1];
        param.name = match[2];
        param.isInt = type == "int";
        param.components = type.starts_with("vec") ? type.back() - '0' : 1;
        if (!parseAnnotation(match[3], param)) {
            fail("expected a default and optional range after //, like: 0.5 [0, 2]");
        }
        param.value = param.defaultValue;

        // The std140 rules: vec2 starts at a multiple of 8 bytes, vec3 and vec4 at one of 16
        const size_t alignment = param.components == 1 ? 4 : param.components == 2 ? 8 : 16;
        param.offset = alignUp(result.size, alignment);
        result.size = param.offset + param.components * sizeof(float);
        result.params.push_back(param);
    }

    if (inBlock) throw std::runtime_error(filename + ": the PARAMS block has no closing };");
    return result;
}

ShaderParams::Param& ShaderParams::get(const std::string& name) {
    for (auto& param : params) {
        if (param.name == name) return param;
    }
    throw std::invalid_argument("no shader parameter named " + name);
}

void ShaderParams::reset() {
    for (auto& param : params) param.value = param.defaultValue;
}

void ShaderParams::keepChangesFrom(const ShaderParams& old) {
    for (auto& param : params) {
        for (const auto& before : old.params) {
            const bool sameParam = before.name == param.name && before.isInt == param.isInt &&
                                   before.components == param.components;
            if (!sameParam || before.value == before.defaultValue) continue;

            param.value = before.value;
            if (param.hasRange) {
                for (int i = 0; i < param.components; i++) {
                    param.value[i] = std::clamp(param.value[i], param.min, param.max);
                }
            }
        }
    }
}

std::vector<std::byte> ShaderParams::pack() const {
    // A uniform block is a multiple of 16 bytes, and a buffer can't be empty
    std::vector<std::byte> bytes(alignUp(size == 0 ? 1 : size, 16));
    for (const auto& param : params) {
        if (param.isInt) {
            const auto number = static_cast<int32_t>(param.value[0]);
            std::memcpy(bytes.data() + param.offset, &number, sizeof(number));
        } else {
            std::memcpy(bytes.data() + param.offset, param.value.data(),
                        param.components * sizeof(float));
        }
    }
    return bytes;
}

}  // namespace vge
