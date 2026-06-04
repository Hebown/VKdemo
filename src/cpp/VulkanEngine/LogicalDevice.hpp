#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// 创建逻辑设备
void createLogicalDevice(
    VkPhysicalDevice physicalDevice,
    VkSurfaceKHR surface,
    VkDevice& device,
    VkQueue& graphicsQueue,
    VkQueue& presentQueue
);

} // namespace VulkanEngine
