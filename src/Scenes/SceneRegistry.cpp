#include "SceneRegistry.h"

#include "../Graphics/ShaderFiles.h"
#include "Shader/ShaderScene.h"

// std
#include <random>
#include <stdexcept>

namespace vge {

static std::vector<SceneEntry> buildSceneList(bool includeUncompiled) {
    std::vector<SceneEntry> scenes = getCppScenes();

    // All shaders use the same class, which gets the shader's name as an extra argument
    for (const auto& name : listScreensavers(includeUncompiled)) {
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

    if (getScenes().empty()) throw std::runtime_error("there are no scenes to pick from");

    std::random_device seed;
    std::uniform_int_distribution<size_t> pick{0, getScenes().size() - 1};
    return getScenes()[pick(seed)].name;
}

}  // namespace vge
