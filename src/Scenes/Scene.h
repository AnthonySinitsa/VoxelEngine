#pragma once

#include "../Device/Device.h"
#include "../FrameInfo.h"
#include "../Game/GameObject.h"
#include "../Rendering/Renderer.h"

namespace vge {

class Scene {
   public:
    Scene(VgeDevice& device, Renderer& renderer, VkDescriptorSetLayout globalSetLayout)
        : device{device},
          renderer{renderer},
          globalSetLayout{globalSetLayout} {}
    virtual ~Scene() = default;

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    virtual void init() = 0;
    virtual void render(FrameInfo& frameInfo) = 0;

    // Optional: override only what the scene needs
    virtual void update(FrameInfo& frameInfo) {}
    virtual void updateUbo(GlobalUbo& ubo, FrameInfo& frameInfo) {}
    virtual void renderUI() {}

    GameObject::Map& getGameObjects() {
        return gameObjects;
    }

   protected:
    VgeDevice& device;
    Renderer& renderer;
    VkDescriptorSetLayout globalSetLayout;
    GameObject::Map gameObjects;
};

}  // namespace vge
