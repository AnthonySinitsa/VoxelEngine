#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "AppOptions.h"
#include "Scenes/SceneRegistry.h"
#include "VulkanApplication.h"

int main(int argc, char* argv[]) {
    try {
        vge::AppOptions options = vge::parseOptions(argc, argv);
        if (options.showHelp) {
            vge::printUsage();
            return EXIT_SUCCESS;
        }

        // The editor compiles shaders itself, so it can also open ones that weren't built yet
        if (!options.screensaver) vge::refreshScenes(/*includeUncompiled=*/true);

        // Before the window opens, so a wrong name fails without a flash
        if (options.scene.empty()) options.scene = vge::getDefaultSceneName();
        options.scene = vge::resolveSceneName(options.scene);

        // Created inside the try so that startup errors (no GPU, missing shader) get printed too
        vge::VulkanApplication app{options};
        app.run();
    } catch (const std::invalid_argument& e) {
        std::cerr << e.what() << " (see --help)\n";
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
