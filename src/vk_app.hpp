#pragma once

#include "window.hpp"

class VkApp {
public:
    VkApp(Window& window);
    ~VkApp();

    // 禁止拷贝
    VkApp(const VkApp&) = delete;
    VkApp& operator=(const VkApp&) = delete;

    // 渲染一帧
    void draw();

private:
    Window& m_window;
    
    // Vulkan 核心对象
    VkInstance m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    // ... 更多对象将在后续 Part 添加

    // instance related
    void createInstance();
    bool checkValidationLayerSupport();
    // surface related
    // 为什么 Surface 要在 Physical Device 之前创建？
    // 因为选择 Physical Device 时，我们需要检查它是否支持呈现（present）到这个 Surface。如果不支持，这个 GPU 就不能用。
    void createSurface();

    // 初始化函数（后续 Part 实现）
    void initVulkan();
    void cleanup();
};