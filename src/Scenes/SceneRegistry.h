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

// Every scene the engine knows: the C++ scenes from getCppScenes(), plus every shader in
// shaders/screensavers/, which are found by themselves.
const std::vector<SceneEntry>& getScenes();

// Looks for shaders again. The editor does this while running, so new files show up by themselves.
void refreshScenes(bool includeUncompiled);

// Throws std::invalid_argument, listing the valid names, if there's no such scene
const SceneEntry& findScene(const std::string& name);

// Turns "random" into the name of a real scene, and checks that any other name exists
std::string resolveSceneName(const std::string& name);

// These two differ between VgeEngine and vge, see src/Targets/
std::vector<SceneEntry> getCppScenes();
std::string getDefaultSceneName();

}  // namespace vge
