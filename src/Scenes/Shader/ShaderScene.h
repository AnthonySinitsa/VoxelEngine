#pragma once

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "../../Buffer/Buffer.h"
#include "../../Descriptor/Descriptors.h"
#include "../../Graphics/Pipeline.h"
#include "../Scene.h"
#include "ShaderParams.h"

namespace vge {

// Runs one fragment shader from shaders/screensavers/ over the whole screen
class ShaderScene : public Scene {
public:
    ShaderScene(VgeDevice& device,
                Renderer& renderer,
                VkDescriptorSetLayout globalSetLayout,
                const std::string& name);
    ~ShaderScene() override;

    // The names of all screensavers, from the .frag files. The editor can also use ones that
    // haven't been compiled yet, because it compiles them itself.
    static std::vector<std::string> findShaders(bool includeUncompiled);

    void init() override;
    void update(FrameInfo& frameInfo) override;
    void render(FrameInfo& frameInfo) override;
    void renderUI() override;
    void hotReload() override;

    ShaderParams& getParams() {
        return params;
    }

private:
    void createPipelineLayout();
    void createParamBuffers();
    std::unique_ptr<Pipeline> createPipeline() const;
    std::filesystem::file_time_type newestSourceTime() const;

    std::string shaderPath;  // from the project root, e.g. shaders/screensavers/example.frag
    ShaderParams params;
    double time = 0.0;  // double, so it stays precise after hours
    float seed = 0.f;

    // One buffer and descriptor set per frame in flight: the GPU may still be reading the last one
    std::unique_ptr<VgeDescriptorSetLayout> paramSetLayout;
    std::unique_ptr<VgeDescriptorPool> descriptorPool;
    std::vector<std::unique_ptr<VgeBuffer>> paramBuffers;
    std::vector<VkDescriptorSet> descriptorSets;

    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    std::unique_ptr<Pipeline> pipeline;  // empty until the shader has compiled once

    // For hotReload
    // Newest source file when we last loaded. min(), not {}: zero is the year 2174 on Linux.
    std::filesystem::file_time_type loadedTime = std::filesystem::file_time_type::min();
    std::chrono::steady_clock::time_point nextCheck{};
    bool pipelineMatchesParams = false;
};

}  // namespace vge
