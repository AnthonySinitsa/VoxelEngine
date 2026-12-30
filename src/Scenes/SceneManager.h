#pragma once

#include <memory>
#include <optional>
#include <string>

#include "Scene.h"

namespace vge {

// Owns the scene being shown. Switching only happens in applyRequest(), between frames, so a scene
// is never destroyed while a frame that uses it is being recorded.
class SceneManager {
public:
    SceneManager(VgeDevice& device, Renderer& renderer, VkDescriptorSetLayout globalSetLayout);

    SceneManager(const SceneManager&) = delete;
    SceneManager& operator=(const SceneManager&) = delete;

    // Safe to call at any time, including from the UI
    void requestScene(const std::string& name) {
        request = name;
    }
    void requestUnload() {
        request = "";
    }

    // Carries out the last request, if there is one. Call it outside beginFrame/endFrame.
    void applyRequest();

    // nullptr when no scene is loaded
    Scene* getScene() const {
        return scene.get();
    }
    const std::string& getSceneName() const {
        return sceneName;
    }

private:
    VgeDevice& device;
    Renderer& renderer;
    VkDescriptorSetLayout globalSetLayout;

    std::unique_ptr<Scene> scene;
    std::string sceneName;
    std::optional<std::string> request;  // an empty name means unload
};

}  // namespace vge
