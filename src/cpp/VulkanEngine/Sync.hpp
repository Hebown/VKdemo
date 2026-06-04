#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// 创建同步对象（信号量 + Fence）
void createSyncObjects(
    VkDevice device,
    size_t swapChainImageCount,
    std::vector<VkSemaphore>& imageAvailableSemaphores,
    std::vector<VkSemaphore>& renderFinishedSemaphores,
    std::vector<VkFence>& inFlightFences
);

} // namespace VulkanEngine
