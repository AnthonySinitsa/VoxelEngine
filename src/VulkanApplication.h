#pragma once

#include "AppOptions.h"
#include "Descriptor/Descriptors.h"
#include "Device/Device.h"
#include "Game/GameObject.h"
#include "ImGui/ImGuiManager.h"
#include "Rendering/Renderer.h"
#include "Scenes/SceneManager.h"
#include "Window.h"

// std
#include <vulkan/vulkan_core.h>

#include <memory>

namespace vge {
class VulkanApplication {
public:
    static constexpr int WIDTH = 1800;
    static constexpr int HEIGHT = 900;

    explicit VulkanApplication(const AppOptions& options);
    ~VulkanApplication();

    VulkanApplication(const VulkanApplication&) = delete;
    VulkanApplication& operator=(const VulkanApplication&) = delete;

    void run();

private:
    void loadGameObjects();
    void createDescriptorSetLayout();

    // Must stay first: the window below is created from it
    AppOptions options;

    Window vgeWindow{WIDTH,
                     HEIGHT,
                     "VoxelEngine",
                     options.screensaver,
                     options.monitor,
                     options.screensaver ? "vge-screensaver" : "vge"};
    VgeDevice vgeDevice{vgeWindow};
    Renderer vgeRenderer{vgeWindow, vgeDevice, /*vsync=*/options.screensaver};

    // note: order of desclaration matters
    std::unique_ptr<VgeDescriptorPool> globalPool{};
    std::unique_ptr<VgeDescriptorSetLayout> globalSetLayout{};
    GameObject::Map gameObjects;

    std::unique_ptr<SceneManager> sceneManager;
    std::unique_ptr<VgeImgui> vgeImgui{};  // stays empty in screensaver mode
    Input input{};
};
}  // namespace vge
