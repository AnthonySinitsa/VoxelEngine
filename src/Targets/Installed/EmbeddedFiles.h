#pragma once

#include <cstddef>

namespace vge {

// The build writes these to EmbeddedFiles.cpp in the build folder, see cmake/EmbedFiles.cmake
struct EmbeddedFile {
    const char* path;
    const unsigned char* data;
    size_t size;
};
extern const EmbeddedFile EMBEDDED_FILES[];
extern const size_t EMBEDDED_FILE_COUNT;

}  // namespace vge
