#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// 创建 Framebuffer（带深度附件）
void createFramebuffers(
    VkDevice device,
    VkRenderPass renderPass,
    VkExtent2D swapChainExtent,
    const std::vector<VkImageView>& swapChainImageViews,
    VkImageView depthImageView,
    std::vector<VkFramebuffer>& swapChainFramebuffers
);

} // namespace VulkanEngine
