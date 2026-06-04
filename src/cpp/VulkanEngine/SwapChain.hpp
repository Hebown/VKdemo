#pragma once

#include "Common.hpp"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace VulkanEngine {

// 查询交换链支持
SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);

// 选择最佳表面格式
VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);

// 选择最佳呈现模式
VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);

// 选择交换链尺寸
VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, GLFWwindow* window);

// 创建交换链
void createSwapChain(
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkSurfaceKHR surface,
    GLFWwindow* window,
    VkSwapchainKHR& swapChain,
    std::vector<VkImage>& swapChainImages,
    VkFormat& swapChainImageFormat,
    VkExtent2D& swapChainExtent
);

// 创建 ImageView
void createImageViews(
    VkDevice device,
    VkFormat swapChainImageFormat,
    const std::vector<VkImage>& swapChainImages,
    std::vector<VkImageView>& swapChainImageViews
);

} // namespace VulkanEngine
