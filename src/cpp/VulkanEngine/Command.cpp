#include "Command.hpp"
#include "PhysicalDevice.hpp"
#include <iostream>
#include <stdexcept>

namespace VulkanEngine {

void createCommandPool(
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkSurfaceKHR surface,
    VkCommandPool& commandPool) {

    QueueFamilyIndices queueFamilyIndices =
        findQueueFamilies(physicalDevice, surface);

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

    VkResult result = vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create command pool");
    }

    std::cout << "[Command] Command pool created successfully" << std::endl;
}

void createCommandBuffers(
    VkDevice device,
    VkCommandPool commandPool,
    size_t bufferCount,
    std::vector<VkCommandBuffer>& commandBuffers) {

    commandBuffers.resize(bufferCount);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = (uint32_t)commandBuffers.size();

    VkResult result = vkAllocateCommandBuffers(device, &allocInfo, commandBuffers.data());
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate command buffers");
    }

    std::cout << "[Command] Allocated " << commandBuffers.size() << " command buffers" << std::endl;
}

} // namespace VulkanEngine
