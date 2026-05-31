#pragma once

#include <vulkan/vulkan.h>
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
    VkDevice m_device = VK_NULL_HANDLE;
    // ... 更多对象将在后续 Part 添加

    // instance related
    void createInstance();
    bool checkValidationLayerSupport();
    // 初始化函数（后续 Part 实现）
    void initVulkan();
    void cleanup();
};