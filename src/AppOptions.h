#pragma once

#include <string>

namespace vge {

// What the command line asked for. The defaults are the editor.
struct AppOptions {
    bool screensaver = false;
    bool showHelp = false;
    std::string scene = "galaxy";
    std::string monitor;  // e.g. "DP-1", empty means GLFW's primary monitor
};

// Throws std::invalid_argument if the command line doesn't make sense
AppOptions parseOptions(int argc, char* argv[]);

void printUsage();

}  // namespace vge
