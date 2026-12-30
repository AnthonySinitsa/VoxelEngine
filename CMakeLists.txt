# 1. Set policy minimum as CACHE so dependencies see it
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for dependencies")

# 2. Use range syntax to silence warnings about CMake < 3.10
cmake_minimum_required(VERSION 3.14...3.31)

project(VgeEngine VERSION 0.1.0)

# Without a build type, CMake passes neither -O3 nor -DNDEBUG. Default to Debug so that is explicit.
# Multi-config generators (Visual Studio) pick the type at build time, so leave them alone.
get_property(VGE_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT VGE_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type (Debug or Release)" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# --- Automated Dependencies ---

# GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
)
FetchContent_MakeAvailable(glm)

# TinyObjLoader - FIXED TAG
FetchContent_Declare(
    tinyobjloader
    GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git
    GIT_TAG        v1.0.6
)
FetchContent_MakeAvailable(tinyobjloader)

# ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.89.9-docking
)
FetchContent_MakeAvailable(imgui)

# --- System Dependencies ---
find_package(Vulkan)
if(NOT Vulkan_FOUND)
    message(FATAL_ERROR "Vulkan not found! Please install the Vulkan dependencies:\n"
            "  Arch:   sudo pacman -S vulkan-headers vulkan-icd-loader\n"
            "  Ubuntu: sudo apt install libvulkan-dev\n"
            "  Fedora: sudo dnf install vulkan-headers vulkan-loader-devel\n"
            "  Windows: Install the LunarG Vulkan SDK")
endif()

# --- Source Files ---
# Two programs are built from the same engine code:
#   VgeEngine  for development: reads shaders from this folder, has hot reload and all scenes
#   vge        for installing: has the screensaver shaders inside it and needs no other files
file(GLOB_RECURSE COMMON_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
set(DEV_SOURCES ${COMMON_SOURCES})
list(FILTER DEV_SOURCES INCLUDE REGEX "/src/(Targets/Dev|Scenes/Galaxy|Scenes/Light|systems)/")
file(GLOB INSTALLED_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/Targets/Installed/*.cpp)
list(REMOVE_ITEM COMMON_SOURCES ${DEV_SOURCES} ${INSTALLED_SOURCES})

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

# An object library compiles the shared code once and links it into both programs
add_library(vge_common OBJECT ${COMMON_SOURCES} ${IMGUI_SOURCES})

target_include_directories(vge_common PUBLIC
    ${PROJECT_SOURCE_DIR}/src
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${tinyobjloader_SOURCE_DIR}
    ${Vulkan_INCLUDE_DIRS}
)

target_link_libraries(vge_common
    PUBLIC
    glfw
    glm::glm
    Vulkan::Vulkan
)

add_executable(${PROJECT_NAME} ${DEV_SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE vge_common)
target_compile_definitions(${PROJECT_NAME} PRIVATE ENGINE_DIR="${CMAKE_SOURCE_DIR}/")

# --- Shader Compilation ---
find_program(GLSL_VALIDATOR glslangValidator HINTS
    ${Vulkan_GLSLANG_VALIDATOR_EXECUTABLE}
    /usr/bin
    $ENV{VULKAN_SDK}/Bin/
)

# Crucial: Check if the validator was actually found
if(NOT GLSL_VALIDATOR)
    message(FATAL_ERROR "glslangValidator not found! Cannot compile shaders.\n"
            "Please install the shader compiler:\n"
            "  Arch:   sudo pacman -S glslang\n"
            "  Ubuntu: sudo apt install glslang-tools\n"
            "  Fedora: sudo dnf install glslang")
endif()

# The editor compiles shaders itself for hot reload
target_compile_definitions(${PROJECT_NAME} PRIVATE GLSL_VALIDATOR="${GLSL_VALIDATOR}")

set(SHADER_SOURCE_DIR ${PROJECT_SOURCE_DIR}/shaders)
set(SHADER_LIB_DIR ${SHADER_SOURCE_DIR}/lib)
# CONFIGURE_DEPENDS: notice new shader files on every build
file(GLOB SHADER_LIB_FILES CONFIGURE_DEPENDS "${SHADER_LIB_DIR}/*.glsl")
file(GLOB_RECURSE GLSL_SOURCE_FILES CONFIGURE_DEPENDS
    "${SHADER_SOURCE_DIR}/*.frag"
    "${SHADER_SOURCE_DIR}/*.vert"
    "${SHADER_SOURCE_DIR}/*.comp"
)

foreach(GLSL ${GLSL_SOURCE_FILES})
    # This puts the .spv file right next to the source file (e.g., shaders/Galaxy/test.comp.spv)
    set(SPIRV "${GLSL}.spv")

    add_custom_command(
        OUTPUT ${SPIRV}
        COMMAND ${GLSL_VALIDATOR} -V -I${SHADER_LIB_DIR} ${GLSL} -o ${SPIRV}
        # Any shader may include the library, so a change there recompiles them all
        DEPENDS ${GLSL} ${SHADER_LIB_FILES}
        COMMENT "Compiling shader: ${GLSL}"
    )
    list(APPEND SPIRV_BINARY_FILES ${SPIRV})
endforeach(GLSL)

add_custom_target(Shaders DEPENDS ${SPIRV_BINARY_FILES})
add_dependencies(${PROJECT_NAME} Shaders)

# --- The installed program ---
# Each screensaver goes in twice: compiled to run it, and as text because PARAMS is read from that
file(GLOB SCREENSAVERS CONFIGURE_DEPENDS "${SHADER_SOURCE_DIR}/screensavers/*.frag")
set(EMBEDDED_FILES ${SHADER_SOURCE_DIR}/fullscreen.vert.spv)
foreach(SCREENSAVER ${SCREENSAVERS})
    list(APPEND EMBEDDED_FILES ${SCREENSAVER} ${SCREENSAVER}.spv)
endforeach()

set(EMBED_LINES "")
foreach(FILE ${EMBEDDED_FILES})
    file(RELATIVE_PATH RELATIVE ${PROJECT_SOURCE_DIR} ${FILE})
    string(APPEND EMBED_LINES "${RELATIVE}\n")
endforeach()
set(EMBED_LIST ${CMAKE_BINARY_DIR}/embedded_files.txt)
file(GENERATE OUTPUT ${EMBED_LIST} CONTENT "${EMBED_LINES}")

set(EMBED_SCRIPT ${PROJECT_SOURCE_DIR}/cmake/EmbedFiles.cmake)
set(EMBED_OUTPUT ${CMAKE_BINARY_DIR}/EmbeddedFiles.cpp)
add_custom_command(
    OUTPUT ${EMBED_OUTPUT}
    COMMAND ${CMAKE_COMMAND} -DROOT=${PROJECT_SOURCE_DIR} -DLIST=${EMBED_LIST}
            -DOUTPUT=${EMBED_OUTPUT} -P ${EMBED_SCRIPT}
    DEPENDS ${EMBEDDED_FILES} ${EMBED_LIST} ${EMBED_SCRIPT}
    COMMENT "Building the screensavers into vge"
)

add_executable(vge ${INSTALLED_SOURCES} ${EMBED_OUTPUT})
target_link_libraries(vge PRIVATE vge_common)
# Shaders are compiled by one target only, or a parallel build could write the same file twice
add_dependencies(vge Shaders)

# Own component, so that installing doesn't also install the headers of the dependencies
include(GNUInstallDirs)
install(TARGETS vge RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT vge)
