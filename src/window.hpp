#pragma once

#define GLFW_INCLUDE_VULKAN  // 让 GLFW 自动包含 vulkan.h
#include <GLFW/glfw3.h>

class Window {
public:
    Window(int width, int height, const char* title);
    ~Window();

    // 禁止拷贝
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void pollEvents();
    
    // 获取 GLFW 窗口指针（给 Vulkan 创建表面用）
    GLFWwindow* getGLFWWindow() const { return m_window; }

private:
    GLFWwindow* m_window;
    int m_width;
    int m_height;
};