#include "Scenes/Galaxy/GalaxyScene.h"
#include "Scenes/Light/LightScene.h"
#include "Scenes/SceneRegistry.h"

namespace vge {

// Builds a list entry for any scene class with the usual constructor
template <typename SceneType>
static SceneEntry entry(std::string name) {
    return {std::move(name),
            [](VgeDevice& device, Renderer& renderer, VkDescriptorSetLayout globalSetLayout) {
                return std::make_unique<SceneType>(device, renderer, globalSetLayout);
            }};
}

std::vector<SceneEntry> getCppScenes() {
    // To add a C++ scene: include its header above and add a line here
    return {
        entry<GalaxyScene>("galaxy"),
        entry<LightScene>("light"),
    };
}

std::string getDefaultSceneName() {
    return "galaxy";
}

}  // namespace vge
