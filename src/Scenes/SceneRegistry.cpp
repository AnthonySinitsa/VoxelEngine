#include "SceneRegistry.h"

#include "Galaxy/GalaxyScene.h"
#include "Light/LightScene.h"
#include "Shader/ShaderScene.h"

// std
#include <random>
#include <stdexcept>

namespace vge {

// Builds a list entry for any scene class with the usual constructor
template <typename SceneType>
static SceneEntry entry(std::string name) {
    return {std::move(name),
            [](VgeDevice& device, Renderer& renderer, VkDescriptorSetLayout globalSetLayout) {
                return std::make_unique<SceneType>(device, renderer, globalSetLayout);
            }};
}

static std::vector<SceneEntry> buildSceneList(bool includeUncompiled) {
    // To add a C++ scene: include its header above and add a line here
    std::vector<SceneEntry> scenes{
        entry<GalaxyScene>("galaxy"),
        entry<LightScene>("light"),
    };

    // All shaders use the same class, which gets the shader's name as an extra argument
    for (const auto& name : ShaderScene::findShaders(includeUncompiled)) {
        scenes.push_back({name, [name](VgeDevice& device, Renderer& renderer,
                                       VkDescriptorSetLayout globalSetLayout) {
                              return std::make_unique<ShaderScene>(device, renderer,
                                                                   globalSetLayout, name);
                          }});
    }
    return scenes;
}

static std::vector<SceneEntry>& sceneList() {
    static std::vector<SceneEntry> scenes = buildSceneList(false);
    return scenes;
}

const std::vector<SceneEntry>& getScenes() {
    return sceneList();
}

void refreshScenes(bool includeUncompiled) {
    sceneList() = buildSceneList(includeUncompiled);
}

const SceneEntry& findScene(const std::string& name) {
    std::string available;
    for (const auto& scene : getScenes()) {
        if (scene.name == name) return scene;
        available += " " + scene.name;
    }
    throw std::invalid_argument("unknown scene: " + name + ", available:" + available + " random");
}

std::string resolveSceneName(const std::string& name) {
    if (name != "random") return findScene(name).name;

    std::random_device seed;
    std::uniform_int_distribution<size_t> pick{0, getScenes().size() - 1};
    return getScenes()[pick(seed)].name;
}

}  // namespace vge
