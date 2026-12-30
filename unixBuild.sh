#!/bin/bash

# --- Dependency Checker ---
install_dependencies() {
    echo "Checking for Vulkan dependencies..."

    # We check for vulkan.h (headers) and glslangValidator (shader compiler)
    if [ ! -f "/usr/include/vulkan/vulkan.h" ] || ! command -v glslangValidator &>/dev/null; then
        echo "Missing Vulkan development packages or Shader Compiler!"
        read -p "Would you like to install them now? (y/n) " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            if command -v pacman &>/dev/null; then
                # Arch Linux / Manjaro
                sudo pacman -S --needed vulkan-headers vulkan-icd-loader vulkan-validation-layers glslang
            elif command -v apt-get &>/dev/null; then
                # Ubuntu / Debian / Pop!_OS
                sudo apt-get update
                sudo apt-get install -y libvulkan-dev vulkan-validationlayers glslang-tools
            elif command -v dnf &>/dev/null; then
                # Fedora
                sudo dnf install -y vulkan-headers vulkan-loader-devel vulkan-validation-layers glslang
            else
                echo "Could not detect package manager. Please install Vulkan manually."
                exit 1
            fi
        else
            echo "Cannot build engine without Vulkan. Exiting."
            exit 1
        fi
    else
        echo "All Vulkan dependencies found!"
    fi
}

# --- Arguments ---
usage() {
    echo "Usage: ./unixBuild.sh [debug|release|install] [--run]"
    echo "  debug    validation layers on, no optimization (default)"
    echo "  release  validation layers off, optimized"
    echo "  install  build release, then copy the screensaver to ~/.local/bin/vge"
    echo "  --run    start the engine after a successful build"
}

BUILD_TYPE=Debug
RUN=false
INSTALL=false
for arg in "$@"; do
    case "$arg" in
        debug) BUILD_TYPE=Debug ;;
        release) BUILD_TYPE=Release ;;
        install) BUILD_TYPE=Release; INSTALL=true ;;
        --run) RUN=true ;;
        -h | --help) usage; exit 0 ;;
        *) echo "Unknown argument: $arg"; usage; exit 1 ;;
    esac
done

# Work from the project root, wherever the script is called from
cd "$(dirname "$0")" || exit 1

install_dependencies

BUILD_DIR="build/${BUILD_TYPE,,}"

# The generator is fixed once a folder is configured, so only choose it the first time
GENERATOR=()
if [ ! -f "$BUILD_DIR/CMakeCache.txt" ] && command -v ninja &>/dev/null; then
    GENERATOR=(-G Ninja)
fi

echo "Configuring $BUILD_TYPE in $BUILD_DIR..."
if ! cmake -S . -B "$BUILD_DIR" "${GENERATOR[@]}" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"; then
    echo "CMake configuration failed"
    exit 1
fi

# clangd looks for this file in build/
if [ "$BUILD_TYPE" = Debug ]; then
    ln -sfn debug/compile_commands.json build/compile_commands.json
fi

echo "Building (including shaders)..."
if ! cmake --build "$BUILD_DIR" --parallel "$(nproc)"; then
    echo "Build failed"
    exit 1
fi

echo "Done: ./$BUILD_DIR/VgeEngine"

if [ "$INSTALL" = true ]; then
    if ! cmake --install "$BUILD_DIR" --component vge --prefix "$HOME/.local"; then
        echo "Install failed"
        exit 1
    fi
fi

if [ "$RUN" = true ]; then
    "./$BUILD_DIR/VgeEngine"
fi
