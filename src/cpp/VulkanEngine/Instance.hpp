#pragma once

#include "Common.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace VulkanEngine {

// 创建 Vulkan Instance
void createInstance(VkInstance& instance);

// 检查验证层支持
bool checkValidationLayerSupport();

// 创建窗口 Surface
void createSurface(VkInstance instance, GLFWwindow* window, VkSurfaceKHR& surface);

} // namespace VulkanEngine
