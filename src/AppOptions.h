#pragma once

#include <string>

namespace vge {

// What the command line asked for. The defaults are the editor.
struct AppOptions {
    bool screensaver = false;
    bool showHelp = false;
    bool vsync = true;  // only the editor can turn it off
    std::string scene;        // empty means getDefaultSceneName()
    int fps = 30;             // screensaver frame rate cap, 0 means every screen refresh
    std::string monitor;  // e.g. "DP-1", empty means GLFW's primary monitor
};

// Throws std::invalid_argument if the command line doesn't make sense
AppOptions parseOptions(int argc, char* argv[]);

void printUsage();

}  // namespace vge
