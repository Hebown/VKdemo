#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// ============================================================
// RenderPass 创建
// ============================================================

// 创建主 RenderPass（颜色 + 深度附件）
void createMainRenderPass(
    VkDevice device,
    VkFormat swapChainImageFormat,
    VkFormat depthFormat,
    VkRenderPass& renderPass
);

// 创建 UI RenderPass（仅颜色附件，无深度）
void createUIRenderPass(
    VkDevice device,
    VkFormat swapChainImageFormat,
    VkRenderPass& renderPass
);

// 查找支持的深度格式
VkFormat findDepthFormat(VkPhysicalDevice physicalDevice);

} // namespace VulkanEngine
