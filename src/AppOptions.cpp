#include "AppOptions.h"

#include "Graphics/ShaderFiles.h"
#include "Scenes/SceneRegistry.h"

// std
#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace vge {

static int parseFps(const std::string& text) {
    int fps = 0;
    const char* end = text.data() + text.size();
    auto [parsedUntil, error] = std::from_chars(text.data(), end, fps);
    if (error != std::errc{} || parsedUntil != end || fps < 0) {
        throw std::invalid_argument("--fps needs a whole number, 0 or higher, not " + text);
    }
    return fps;
}

AppOptions parseOptions(int argc, char* argv[]) {
    AppOptions options{};
    bool fpsGiven = false;

    // argv[0] is the program itself, so start at 1
    for (int i = 1; i < argc; i++) {
        std::string_view arg{argv[i]};

        // For flags that take a value: move on to the next argument and return it
        auto nextValue = [&]() -> std::string {
            if (i + 1 >= argc || std::string_view{argv[i + 1]}.starts_with("--")) {
                throw std::invalid_argument(std::string{arg} + " needs a value");
            }
            return argv[++i];
        };

        if (arg == "--screensaver") {
            options.screensaver = true;
        } else if (arg == "--scene") {
            options.scene = nextValue();
        } else if (arg == "--monitor") {
            options.monitor = nextValue();
        } else if (arg == "--no-vsync") {
            options.vsync = false;
        } else if (arg == "--fps") {
            options.fps = parseFps(nextValue());
            fpsGiven = true;
        } else if (arg == "--help" || arg == "-h") {
            options.showHelp = true;
        } else {
            throw std::invalid_argument("unknown option: " + std::string{arg});
        }
    }

    if (!options.monitor.empty() && !options.screensaver) {
        throw std::invalid_argument("--monitor only works together with --screensaver");
    }

    if (!options.vsync && options.screensaver) {
        throw std::invalid_argument("--no-vsync only works in the editor, not with --screensaver");
    }
    if (fpsGiven && !options.screensaver) {
        throw std::invalid_argument("--fps only works together with --screensaver");
    }

    return options;
}

void printUsage() {
    std::cout << "Usage: " << (isInstalledBuild() ? "vge" : "VgeEngine")
              << " [options]\n"
                 "  (no options)      open the editor\n"
                 "  --screensaver     fullscreen, no UI, no cursor (any input quits)\n"
                 "  --scene <name>    scene to start with, "
              << getDefaultSceneName()
              << " by default (see below)\n"
                 "  --monitor <name>  monitor for the screensaver, e.g. DP-1\n"
                 "  --fps <number>    screensaver fps cap, 30 by default, 0 = screen refresh rate\n"
                 "  --no-vsync        editor without a frame rate limit, to see how fast a scene can run\n"
                 "  --help            show this text\n"
                 "Scenes: random";
    for (const auto& scene : getScenes()) std::cout << ", " << scene.name;
    std::cout << "\n";
}

}  // namespace vge
