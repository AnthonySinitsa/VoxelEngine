#include "AppOptions.h"

// std
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace vge {

AppOptions parseOptions(int argc, char* argv[]) {
    AppOptions options{};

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
        } else if (arg == "--help" || arg == "-h") {
            options.showHelp = true;
        } else {
            throw std::invalid_argument("unknown option: " + std::string{arg});
        }
    }

    if (!options.monitor.empty() && !options.screensaver) {
        throw std::invalid_argument("--monitor only works together with --screensaver");
    }

    return options;
}

void printUsage() {
    std::cout << "Usage: VgeEngine [options]\n"
                 "  (no options)      open the editor\n"
                 "  --screensaver     fullscreen, no UI, no cursor (Escape quits)\n"
                 "  --scene <name>    scene to start with: galaxy (default) or light\n"
                 "  --monitor <name>  monitor for the screensaver, e.g. DP-1\n"
                 "  --help            show this text\n";
}

}  // namespace vge
