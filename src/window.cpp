#include "window.hpp"
#include <stdexcept>

Window::Window(int width, int height, const char* title)
    : m_width(width), m_height(height) {
    
    // 01: 初始化 GLFW
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    // 02: 告诉 GLFW 不要创建 OpenGL 上下文
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    // 03: 禁止窗口大小调整（简化后续交换链重建）
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    // 04: 创建窗口
    m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!m_window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }
}

Window::~Window() {
    if (m_window) {
        glfwDestroyWindow(m_window);
    }
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(m_window);
}

void Window::pollEvents() {
    glfwPollEvents();
}