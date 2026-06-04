#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// 创建命令池
void createCommandPool(
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkSurfaceKHR surface,
    VkCommandPool& commandPool
);

// 分配命令缓冲
void createCommandBuffers(
    VkDevice device,
    VkCommandPool commandPool,
    size_t bufferCount,
    std::vector<VkCommandBuffer>& commandBuffers
);

} // namespace VulkanEngine
