#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Scene.h"

namespace vge {

struct SceneEntry {
    std::string name;  // used by --scene and shown in the editor
    std::function<std::unique_ptr<Scene>(VgeDevice&, Renderer&, VkDescriptorSetLayout)> create;
};

// Every scene the engine knows. Add new ones to the list in SceneRegistry.cpp.
const std::vector<SceneEntry>& getScenes();

// Throws std::invalid_argument, listing the valid names, if there's no such scene
const SceneEntry& findScene(const std::string& name);

// Turns "random" into the name of a real scene, and checks that any other name exists
std::string resolveSceneName(const std::string& name);

}  // namespace vge
