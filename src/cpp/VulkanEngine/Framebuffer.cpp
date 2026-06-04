#include "Framebuffer.hpp"
#include <iostream>
#include <stdexcept>
#include <array>

namespace VulkanEngine {

void createFramebuffers(
    VkDevice device,
    VkRenderPass renderPass,
    VkExtent2D swapChainExtent,
    const std::vector<VkImageView>& swapChainImageViews,
    VkImageView depthImageView,
    std::vector<VkFramebuffer>& swapChainFramebuffers) {

    swapChainFramebuffers.resize(swapChainImageViews.size());

    for (size_t i = 0; i < swapChainImageViews.size(); i++) {
        std::array<VkImageView, 2> attachments = {
            swapChainImageViews[i],
            depthImageView
        };

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass;
        framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = swapChainExtent.width;
        framebufferInfo.height = swapChainExtent.height;
        framebufferInfo.layers = 1;

        VkResult result = vkCreateFramebuffer(
            device, &framebufferInfo, nullptr, &swapChainFramebuffers[i]
        );

        if (result != VK_SUCCESS) {
            throw std::runtime_error("Failed to create framebuffer");
        }
    }

    std::cout << "[Framebuffer] Created " << swapChainFramebuffers.size()
              << " framebuffers (color + depth)" << std::endl;
}

} // namespace VulkanEngine
