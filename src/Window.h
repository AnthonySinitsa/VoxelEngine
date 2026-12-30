#pragma once

#include <vulkan/vulkan_core.h>

#include <cstdint>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <string>

namespace vge {
class Window {
public:
    // appId is the name Wayland window rules match on.
    // monitorName picks the monitor for fullscreen, empty means GLFW's primary monitor
    Window(int w, int h, std::string name, bool fullscreen = false, std::string monitorName = "",
           std::string appId = "vge");
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() {
        return glfwWindowShouldClose(window);
    }
    VkExtent2D getExtent() {
        return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
    }
    bool wasWindowResized() {
        return frameBufferResized;
    }
    void resetWindowResizedFlag() {
        frameBufferResized = false;
    }
    GLFWwindow* getGLFWwindow() const {
        return window;
    }

    void createWindowSurface(VkInstance instance, VkSurfaceKHR* surface);
    void toggleFullscreen();
    void hideCursor();
    // From now on, any key, click, scroll or real mouse movement closes the window
    void closeOnInput();

private:
    static void frameBufferResizeCallback(GLFWwindow* window, int width, int height);

    void initWindow();
    static void closeOnMouseMove(GLFWwindow* window, double x, double y);
    static GLFWmonitor* findMonitor(const std::string& name);

    int width;
    int height;
    bool frameBufferResized = false;
    bool isFullscreen = false;

    std::string windowName;
    std::string monitorName;
    std::string appId;

    // For closeOnInput
    double inputStartTime = 0.0;
    double startMouseX = 0.0;
    double startMouseY = 0.0;
    bool hasStartMouse = false;

    GLFWwindow* window;
};
}  // namespace vge
