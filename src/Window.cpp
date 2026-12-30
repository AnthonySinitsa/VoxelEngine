#include "Window.h"

#include <GLFW/glfw3.h>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace vge {
Window::Window(int w, int h, std::string name, bool fullscreen, std::string monitorName,
               std::string appId)
    : width{w},
      height{h},
      isFullscreen{fullscreen},
      windowName{std::move(name)},
      monitorName{std::move(monitorName)},
      appId{std::move(appId)} {
    initWindow();
}

Window::~Window() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Window::initWindow() {
    if (!glfwInit()) {
        throw std::runtime_error("failed to initialize GLFW");
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, appId.c_str());

    if (isFullscreen) {
        GLFWmonitor* monitor = findMonitor(monitorName);
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwWindowHint(GLFW_RED_BITS, mode->redBits);
        glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
        glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);
        window = glfwCreateWindow(mode->width, mode->height, windowName.c_str(), monitor, nullptr);
    } else {
        window = glfwCreateWindow(width, height, windowName.c_str(), nullptr, nullptr);
    }

    if (window == nullptr) {
        throw std::runtime_error("failed to create window");
    }

    // A fullscreen window gets the monitor's size, not the one we were given
    glfwGetFramebufferSize(window, &width, &height);

    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, frameBufferResizeCallback);
}

GLFWmonitor* Window::findMonitor(const std::string& name) {
    int count = 0;
    GLFWmonitor** monitors = glfwGetMonitors(&count);
    if (count == 0) {
        throw std::runtime_error("no monitors found");
    }
    if (name.empty()) {
        return glfwGetPrimaryMonitor();
    }

    std::string available;
    for (int i = 0; i < count; i++) {
        const std::string monitorName = glfwGetMonitorName(monitors[i]);
        if (monitorName == name) {
            return monitors[i];
        }
        available += " " + monitorName;
    }
    throw std::runtime_error("no monitor named " + name + ", available:" + available);
}

void Window::hideCursor() {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);
}

void Window::closeOnInput() {
    inputStartTime = glfwGetTime();

    // Only presses count: letting go of the Enter key that started us must not quit
    glfwSetKeyCallback(window, [](GLFWwindow* w, int, int, int action, int) {
        if (action == GLFW_PRESS) glfwSetWindowShouldClose(w, GLFW_TRUE);
    });
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int, int action, int) {
        if (action == GLFW_PRESS) glfwSetWindowShouldClose(w, GLFW_TRUE);
    });
    glfwSetScrollCallback(
        window, [](GLFWwindow* w, double, double) { glfwSetWindowShouldClose(w, GLFW_TRUE); });
    glfwSetCursorPosCallback(window, closeOnMouseMove);
}

void Window::closeOnMouseMove(GLFWwindow* window, double x, double y) {
    constexpr double GRACE_SECONDS = 0.5;
    constexpr double MIN_DISTANCE = 10.0;  // pixels, so a nudged desk doesn't quit

    auto vgeWindow = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));

    // Going fullscreen moves the window under a still cursor, which looks like mouse movement.
    // So keep updating the starting point until the window has settled.
    bool settling = glfwGetTime() - vgeWindow->inputStartTime < GRACE_SECONDS;
    if (settling || !vgeWindow->hasStartMouse) {
        vgeWindow->startMouseX = x;
        vgeWindow->startMouseY = y;
        vgeWindow->hasStartMouse = true;
        return;
    }

    if (std::hypot(x - vgeWindow->startMouseX, y - vgeWindow->startMouseY) > MIN_DISTANCE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

void Window::createWindowSurface(VkInstance instance, VkSurfaceKHR* surface) {
    if (glfwCreateWindowSurface(instance, window, nullptr, surface) != VK_SUCCESS) {
        throw std::runtime_error("failed to create window surface");
    }
}

void Window::frameBufferResizeCallback(GLFWwindow* window, int width, int height) {
    auto vgeWindow = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));
    vgeWindow->frameBufferResized = true;
    vgeWindow->width = width;
    vgeWindow->height = height;
}

void Window::toggleFullscreen() {
    if (isFullscreen) {
        glfwSetWindowMonitor(window, nullptr, 0, 0, width, height, GLFW_DONT_CARE);
    } else {
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    }
    isFullscreen = !isFullscreen;
    frameBufferResized = true;
}

}  // namespace vge
