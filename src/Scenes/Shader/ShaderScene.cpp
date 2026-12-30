#include "ShaderScene.h"

#include "../../Graphics/ShaderCompiler.h"
#include "imgui.h"

// std
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

#ifndef ENGINE_DIR
#define ENGINE_DIR "../"
#endif

namespace vge {

static const std::string SHADER_FOLDER = "shaders/screensavers/";

// Must match FrameInputs in shaders/lib/screensaver.glsl
struct FrameInputs {
    glm::vec2 resolution;
    glm::vec2 desktopOffset;
    glm::vec2 desktopSize;
    float time;
    float seed;
};

static std::string readText(const std::string& path) {
    std::ifstream file{path};
    if (!file) throw std::runtime_error("failed to open file: " + path);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

std::vector<std::string> ShaderScene::findShaders(bool includeUncompiled) {
    namespace fs = std::filesystem;
    std::vector<std::string> names;

    const fs::path folder = ENGINE_DIR + SHADER_FOLDER;
    if (!fs::is_directory(folder)) return names;

    for (const auto& file : fs::directory_iterator{folder}) {
        if (file.path().extension() != ".frag") continue;
        if (includeUncompiled || fs::exists(file.path().string() + ".spv")) {
            names.push_back(file.path().stem().string());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

ShaderScene::ShaderScene(VgeDevice& device,
                         Renderer& renderer,
                         VkDescriptorSetLayout globalSetLayout,
                         const std::string& name)
    : Scene(device, renderer, globalSetLayout), shaderPath{SHADER_FOLDER + name + ".frag"} {
    init();
}

ShaderScene::~ShaderScene() {
    vkDestroyPipelineLayout(device.device(), pipelineLayout, nullptr);
}

void ShaderScene::init() {
    std::random_device random;
    seed = std::uniform_real_distribution<float>{0.f, 1.f}(random);

    createPipelineLayout();

    // A mistake in the shader isn't thrown but kept as the scene's error, so that the editor stays
    // open and hotReload() can pick up the fix
    try {
        params = ShaderParams::parse(readText(ENGINE_DIR + shaderPath), shaderPath);
        createParamBuffers();
        pipeline = createPipeline();

        loadedTime = std::filesystem::last_write_time(ENGINE_DIR + shaderPath + ".spv");
        pipelineMatchesParams = newestSourceTime() <= loadedTime;
    } catch (const std::exception& e) {
        error = e.what();
    }
}

std::filesystem::file_time_type ShaderScene::newestSourceTime() const {
    namespace fs = std::filesystem;
    fs::file_time_type newest = fs::last_write_time(ENGINE_DIR + shaderPath);
    for (const auto& file : fs::directory_iterator{ENGINE_DIR "shaders/lib"}) {
        newest = std::max(newest, file.last_write_time());
    }
    return newest;
}

void ShaderScene::hotReload() {
    // Asking for file times is cheap, but there's no need to do it thousands of times a second
    const auto now = std::chrono::steady_clock::now();
    if (now < nextCheck) return;
    nextCheck = now + std::chrono::milliseconds(200);

    try {
        const auto newest = newestSourceTime();
        if (newest <= loadedTime) return;
        // Remember it before compiling: a save during the compile then counts as a new change
        loadedTime = newest;
    } catch (const std::filesystem::filesystem_error&) {
        return;  // some text editors replace the file when saving, so it can be gone for a moment
    }

    try {
        // Everything that can fail comes first, while the old version is still in place
        auto newParams = ShaderParams::parse(readText(ENGINE_DIR + shaderPath), shaderPath);
        if (std::string errors = compileShader(shaderPath); !errors.empty()) {
            throw std::runtime_error(errors);
        }
        auto newPipeline = createPipeline();

        // Earlier frames may still be drawing with the old pipeline and buffers
        vkDeviceWaitIdle(device.device());
        newParams.keepChangesFrom(params);
        params = std::move(newParams);
        createParamBuffers();
        pipeline = std::move(newPipeline);
        pipelineMatchesParams = true;
        error.clear();
        std::cout << "Reloaded " << shaderPath << std::endl;
    } catch (const std::exception& e) {
        error = e.what();
        std::cerr << error << std::endl;
        if (!pipelineMatchesParams) {
            // The .spv was already older than the source when we opened it, so drawing it with
            // the new parameters would show garbage. Show nothing until the shader is fixed.
            vkDeviceWaitIdle(device.device());
            pipeline.reset();
        }
    }
}

void ShaderScene::createParamBuffers() {
    constexpr int FRAMES = VgeSwapChain::MAX_FRAMES_IN_FLIGHT;

    descriptorPool = VgeDescriptorPool::Builder(device)
                         .setMaxSets(FRAMES)
                         .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FRAMES)
                         .build();

    descriptorSets.resize(FRAMES);
    paramBuffers.clear();
    for (int i = 0; i < FRAMES; i++) {
        paramBuffers.push_back(std::make_unique<VgeBuffer>(device, params.pack().size(), 1,
                                                           VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
        paramBuffers[i]->map();

        auto bufferInfo = paramBuffers[i]->descriptorInfo();
        if (!VgeDescriptorWriter(*paramSetLayout, *descriptorPool)
                 .writeBuffer(0, &bufferInfo)
                 .build(descriptorSets[i])) {
            throw std::runtime_error("failed to allocate shader parameter descriptors");
        }
    }
}

void ShaderScene::createPipelineLayout() {
    paramSetLayout =
        VgeDescriptorSetLayout::Builder(device)
            .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.size = sizeof(FrameInputs);

    VkDescriptorSetLayout setLayout = paramSetLayout->getDescriptorSetLayout();
    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &setLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;
    if (vkCreatePipelineLayout(device.device(), &layoutInfo, nullptr, &pipelineLayout) !=
        VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout for " + shaderPath);
    }
}

std::unique_ptr<Pipeline> ShaderScene::createPipeline() const {
    PipelineConfigInfo config{};
    Pipeline::defaultPipelineConfigInfo(config);
    // The vertex shader makes up its own triangle, and nothing can be in front of it
    config.bindingDescriptions.clear();
    config.attributeDescriptions.clear();
    config.depthStencilInfo.depthTestEnable = VK_FALSE;
    config.depthStencilInfo.depthWriteEnable = VK_FALSE;
    config.renderPass = renderer.getSwapChainRenderPass();
    config.pipelineLayout = pipelineLayout;
    return std::make_unique<Pipeline>(device, "shaders/fullscreen.vert.spv", shaderPath + ".spv",
                                      config);
}

void ShaderScene::update(FrameInfo& frameInfo) {
    time += frameInfo.frameTime;
    if (!pipeline) return;

    auto bytes = params.pack();
    paramBuffers[frameInfo.frameIndex]->writeToBuffer(bytes.data());
    paramBuffers[frameInfo.frameIndex]->flush();
}

void ShaderScene::render(FrameInfo& frameInfo) {
    if (!pipeline) return;

    const VkExtent2D extent = renderer.getExtent();

    FrameInputs inputs{};
    inputs.resolution = {extent.width, extent.height};
    // Until the monitors are synced, each one acts as if it's the whole desktop
    inputs.desktopOffset = {0.f, 0.f};
    inputs.desktopSize = inputs.resolution;
    inputs.time = static_cast<float>(time);
    inputs.seed = seed;

    pipeline->bind(frameInfo.commandBuffer);
    vkCmdBindDescriptorSets(frameInfo.commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipelineLayout, 0, 1, &descriptorSets[frameInfo.frameIndex], 0,
                            nullptr);
    vkCmdPushConstants(frameInfo.commandBuffer, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(inputs), &inputs);
    vkCmdDraw(frameInfo.commandBuffer, 3, 1, 0, 0);
}

void ShaderScene::renderUI() {
    ImGui::Text("Shader Parameters");

    for (auto& param : params.all()) {
        const char* label = param.name.c_str();
        float* value = param.value.data();

        if (param.isInt) {
            int number = static_cast<int>(value[0]);
            const bool changed =
                param.hasRange ? ImGui::SliderInt(label, &number, static_cast<int>(param.min),
                                                  static_cast<int>(param.max))
                               : ImGui::DragInt(label, &number);
            if (changed) value[0] = static_cast<float>(number);
        } else if (param.hasRange) {
            ImGui::SliderScalarN(label, ImGuiDataType_Float, value, param.components, &param.min,
                                 &param.max, "%.3f");
        } else if (param.components == 3) {
            ImGui::ColorEdit3(label, value, ImGuiColorEditFlags_Float);
        } else if (param.components == 4) {
            ImGui::ColorEdit4(label, value, ImGuiColorEditFlags_Float);
        } else {
            ImGui::DragScalarN(label, ImGuiDataType_Float, value, param.components, 0.01f);
        }
    }

    if (ImGui::Button("Reset Parameters")) params.reset();
    ImGui::SameLine();
    if (ImGui::Button("Restart Time")) time = 0.0;
}

}  // namespace vge
