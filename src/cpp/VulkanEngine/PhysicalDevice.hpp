#pragma once

#include "Common.hpp"

namespace VulkanEngine {

// 查找队列族索引
QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface);

// 检查设备扩展支持
bool checkDeviceExtensionSupport(VkPhysicalDevice device);

// 检查设备是否合适
bool isDeviceSuitable(VkPhysicalDevice device, VkSurfaceKHR surface);

// 选择物理设备
void pickPhysicalDevice(VkInstance instance, VkSurfaceKHR surface, VkPhysicalDevice& physicalDevice);

} // namespace VulkanEngine
