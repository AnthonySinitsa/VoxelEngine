#include "SceneManager.h"

#include "SceneRegistry.h"

// std
#include <iostream>
#include <utility>

namespace vge {

SceneManager::SceneManager(VgeDevice& device,
                           Renderer& renderer,
                           VkDescriptorSetLayout globalSetLayout)
    : device{device}, renderer{renderer}, globalSetLayout{globalSetLayout} {}

void SceneManager::applyRequest() {
    if (!request) return;
    const std::string name = *std::exchange(request, std::nullopt);

    if (scene) {
        // Earlier frames may still be drawing with the old scene's buffers and pipelines
        vkDeviceWaitIdle(device.device());
        scene.reset();
        sceneName.clear();
    }

    if (!name.empty()) {
        scene = findScene(name).create(device, renderer, globalSetLayout);
        sceneName = name;
        std::cout << "Scene: " << name << std::endl;
    }
}

}  // namespace vge
