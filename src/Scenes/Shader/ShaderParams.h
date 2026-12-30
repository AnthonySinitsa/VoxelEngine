#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace vge {

// The PARAMS block of a screensaver shader. The names, types, defaults and slider ranges are read
// from the GLSL source, so a parameter is only ever declared once.
class ShaderParams {
public:
    struct Param {
        std::string name;
        bool isInt = false;
        int components = 1;  // 1 for float and int, 2 to 4 for vectors
        bool hasRange = false;
        float min = 0.f;
        float max = 1.f;
        std::array<float, 4> defaultValue{};
        std::array<float, 4> value{};
        size_t offset = 0;  // bytes from the start of the block
    };

    // Throws std::runtime_error with the file and line if the block has a mistake in it.
    // A shader without a PARAMS block simply has no parameters.
    static ShaderParams parse(const std::string& source, const std::string& filename);

    std::vector<Param>& all() {
        return params;
    }

    // For changing a value from code. Throws std::invalid_argument if there's no such parameter.
    Param& get(const std::string& name);

    void reset();

    // For hot reload: take over the values that were changed by hand, where they still fit.
    // Values nobody touched keep the new defaults, so editing a default in the shader works.
    void keepChangesFrom(const ShaderParams& old);

    // The values, laid out the way the shader expects them
    std::vector<std::byte> pack() const;

private:
    std::vector<Param> params;
    size_t size = 0;
};

}  // namespace vge
