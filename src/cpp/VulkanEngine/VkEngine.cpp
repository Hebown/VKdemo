#include "VkEngine.hpp"
#include "Instance.hpp"
#include "PhysicalDevice.hpp"
#include "LogicalDevice.hpp"
#include "SwapChain.hpp"
#include "RenderPass.hpp"
#include "PipelineBuilder.hpp"
#include "Framebuffer.hpp"
#include "Command.hpp"
#include "Buffer.hpp"
#include "Sync.hpp"
#include <iostream>
#include <stdexcept>
#include <array>

namespace VulkanEngine {

// ============================================================
// 构造 / 析构
// ============================================================
VkEngine::VkEngine(GLFWwindow* window, int width, int height)
    : m_window(window), m_width(width), m_height(height) {
    initVulkan();
}

VkEngine::~VkEngine() {
    cleanup();
}

// ============================================================
// Getter
// ============================================================
VkPipeline VkEngine::getPipeline(PipelineType type) const {
    auto it = m_pipelines.find(type);
    if (it != m_pipelines.end()) return it->second;
    return VK_NULL_HANDLE;
}

VkPipelineLayout VkEngine::getPipelineLayout(PipelineType type) const {
    auto it = m_pipelineLayouts.find(type);
    if (it != m_pipelineLayouts.end()) return it->second;
    return VK_NULL_HANDLE;
}

// ============================================================
// 添加 RenderObject
// ============================================================
size_t VkEngine::addRenderObject(const RenderObject& obj) {
    m_renderObjects.push_back(obj);
    return m_renderObjects.size() - 1;
}

// ============================================================
// 初始化 Vulkan
// ============================================================
void VkEngine::initVulkan() {
    // 1. Instance
    createInstance(m_instance);

    // 2. Surface
    createSurface(m_instance, m_window, m_surface);

    // 3. Physical Device
    pickPhysicalDevice(m_instance, m_surface, m_physicalDevice);

    // 4. Logical Device
    createLogicalDevice(m_physicalDevice, m_surface, m_device, m_graphicsQueue, m_presentQueue);

    // 5. SwapChain
    createSwapChain(m_physicalDevice, m_device, m_surface, m_window,
                    m_swapChain, m_swapChainImages, m_swapChainImageFormat, m_swapChainExtent);

    // 6. Image Views
    createImageViews(m_device, m_swapChainImageFormat, m_swapChainImages, m_swapChainImageViews);

    // 7. 深度格式
    m_depthFormat = findDepthFormat(m_physicalDevice);

    // 8. Main RenderPass（颜色 + 深度）
    createMainRenderPass(m_device, m_swapChainImageFormat, m_depthFormat, m_mainRenderPass);

    // 9. 深度资源
    createDepthResources();

    // 10. Framebuffers（带深度附件）
    createFramebuffers(m_device, m_mainRenderPass, m_swapChainExtent,
                       m_swapChainImageViews, m_depthImageView, m_swapChainFramebuffers);

    // 11. Command Pool
    createCommandPool(m_physicalDevice, m_device, m_surface, m_commandPool);

    // 12. 创建所有管线（使用 PipelineBuilder）
    createPipelines();

    // 13. Command Buffers
    createCommandBuffers(m_device, m_commandPool, m_swapChainFramebuffers.size(), m_commandBuffers);

    // 14. Sync Objects
    createSyncObjects(m_device, m_swapChainImages.size(),
                      m_imageAvailableSemaphores, m_renderFinishedSemaphores, m_inFlightFences);

    std::cout << "[VkEngine] Vulkan initialization complete!" << std::endl;
}

// ============================================================
// 创建深度资源
// ============================================================
void VkEngine::createDepthResources() {
    VkDeviceSize imageSize = m_swapChainExtent.width * m_swapChainExtent.height * 4;

    // 创建深度图像
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = m_swapChainExtent.width;
    imageInfo.extent.height = m_swapChainExtent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = m_depthFormat;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = vkCreateImage(m_device, &imageInfo, nullptr, &m_depthImage);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create depth image");
    }

    // 分配内存
    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(m_device, m_depthImage, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        m_physicalDevice,
        memRequirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
    );

    result = vkAllocateMemory(m_device, &allocInfo, nullptr, &m_depthImageMemory);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate depth image memory");
    }

    vkBindImageMemory(m_device, m_depthImage, m_depthImageMemory, 0);

    // 创建 ImageView
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = m_depthImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = m_depthFormat;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    result = vkCreateImageView(m_device, &viewInfo, nullptr, &m_depthImageView);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create depth image view");
    }

    std::cout << "[VkEngine] Depth resources created" << std::endl;
}

// ============================================================
// 创建所有管线（使用 PipelineBuilder）
// ============================================================
void VkEngine::createPipelines() {
    // 着色器路径（相对于运行时工作目录 build/bin）
    const std::string shaderDir = "shaders/";
    std::string vertPath = shaderDir + "shader.vert.spv";
    std::string fragPath = shaderDir + "shader.frag.spv";

    // 获取顶点输入描述
    auto bindingDesc = VertexPosColor::getBindingDescription();
    auto attribsArray = VertexPosColor::getAttributeDescriptions();
    std::vector<VkVertexInputAttributeDescription> attribsVec(
        attribsArray.begin(), attribsArray.end()
    );

    auto bindingDescUV = VertexPosUV::getBindingDescription();
    auto attribsArrayUV = VertexPosUV::getAttributeDescriptions();
    std::vector<VkVertexInputAttributeDescription> attribsVecUV(
        attribsArrayUV.begin(), attribsArrayUV.end()
    );

    // ---- Opaque Pipeline（不透明物体） ----
    {
        PipelineBuilder builder(m_device, m_mainRenderPass, m_swapChainExtent);
        builder
            .setShaders(vertPath, fragPath)
            .setVertexInput(bindingDesc, attribsVec)
            .setTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .setCullMode(VK_CULL_MODE_BACK_BIT)
            .setFrontFace(VK_FRONT_FACE_CLOCKWISE)
            .setDepthTest(VK_TRUE, VK_COMPARE_OP_LESS, VK_TRUE)
            .setBlendingOpaque()
            .build(m_pipelines[PipelineType::Opaque], m_pipelineLayouts[PipelineType::Opaque]);

        builder.cleanup(m_device);
        std::cout << "[VkEngine] Opaque pipeline created" << std::endl;
    }

    // ---- Transparent Pipeline（透明物体） ----
    {
        PipelineBuilder builder(m_device, m_mainRenderPass, m_swapChainExtent);
        builder
            .setShaders(vertPath, fragPath)
            .setVertexInput(bindingDesc, attribsVec)
            .setTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .setCullMode(VK_CULL_MODE_BACK_BIT)
            .setFrontFace(VK_FRONT_FACE_CLOCKWISE)
            .setDepthTest(VK_TRUE, VK_COMPARE_OP_LESS, VK_FALSE)
            .setBlendingAlphaBlend()
            .build(m_pipelines[PipelineType::Transparent], m_pipelineLayouts[PipelineType::Transparent]);

        builder.cleanup(m_device);
        std::cout << "[VkEngine] Transparent pipeline created" << std::endl;
    }

    // ---- UI Pipeline（2D UI，无深度） ----
    {
        PipelineBuilder builder(m_device, m_mainRenderPass, m_swapChainExtent);
        builder
            .setShaders(vertPath, fragPath)
            .setVertexInput(bindingDescUV, attribsVecUV)
            .setTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
            .setCullMode(VK_CULL_MODE_NONE)
            .setFrontFace(VK_FRONT_FACE_CLOCKWISE)
            .setDepthTest(VK_FALSE, VK_COMPARE_OP_LESS, VK_FALSE)
            .setBlendingAlphaBlend()
            .build(m_pipelines[PipelineType::UI], m_pipelineLayouts[PipelineType::UI]);

        builder.cleanup(m_device);
        std::cout << "[VkEngine] UI pipeline created" << std::endl;
    }

    std::cout << "[VkEngine] All pipelines created successfully" << std::endl;
}

// ============================================================
// 录制 Command Buffer
// ============================================================
void VkEngine::recordCommandBuffer(VkCommandBuffer cmdBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = 0;
    beginInfo.pInheritanceInfo = nullptr;

    VkResult result = vkBeginCommandBuffer(cmdBuffer, &beginInfo);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to begin recording command buffer");
    }

    // 开始 RenderPass
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_mainRenderPass;
    renderPassInfo.framebuffer = m_swapChainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = m_swapChainExtent;

    // 清除颜色（颜色 + 深度）
    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = {{0.02f, 0.02f, 0.1f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};

    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(cmdBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    // 遍历所有 RenderObject 并绘制
    VkPipeline currentPipeline = VK_NULL_HANDLE;

    for (const auto& obj : m_renderObjects) {
        // 如果管线不同，切换管线
        if (obj.pipeline != currentPipeline) {
            vkCmdBindPipeline(cmdBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, obj.pipeline);
            currentPipeline = obj.pipeline;
        }

        // 绑定顶点缓冲
        VkBuffer vertexBuffers[] = {obj.vertexBuffer};
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmdBuffer, 0, 1, vertexBuffers, offsets);

        // 绘制
        if (obj.hasIndices) {
            vkCmdBindIndexBuffer(cmdBuffer, obj.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cmdBuffer, obj.indexCount, 1, 0, 0, 0);
        } else {
            vkCmdDraw(cmdBuffer, obj.vertexCount, 1, 0, 0);
        }
    }

    // 结束 RenderPass
    vkCmdEndRenderPass(cmdBuffer);

    // 结束录制
    result = vkEndCommandBuffer(cmdBuffer);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to record command buffer");
    }
}

// ============================================================
// draw() — 每帧调用
// ============================================================
void VkEngine::draw() {
    // 等待当前帧的 Fence
    vkWaitForFences(
        m_device,
        1,
        &m_inFlightFences[m_currentFrame],
        VK_TRUE,
        UINT64_MAX
    );

    // 获取交换链图像
    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(
        m_device,
        m_swapChain,
        UINT64_MAX,
        m_imageAvailableSemaphores[m_currentFrame],
        VK_NULL_HANDLE,
        &imageIndex
    );

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        throw std::runtime_error("Failed to acquire swap chain image");
    }

    // 重置 Fence
    vkResetFences(m_device, 1, &m_inFlightFences[m_currentFrame]);

    // 重置并录制 CommandBuffer
    vkResetCommandBuffer(m_commandBuffers[imageIndex], 0);
    recordCommandBuffer(m_commandBuffers[imageIndex], imageIndex);

    // 提交 CommandBuffer
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    VkSemaphore waitSemaphores[] = { m_imageAvailableSemaphores[m_currentFrame] };
    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &m_commandBuffers[imageIndex];

    VkSemaphore signalSemaphores[] = { m_renderFinishedSemaphores[imageIndex] };
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    result = vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, m_inFlightFences[m_currentFrame]);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to submit draw command buffer");
    }

    // 呈现
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_swapChain;
    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(m_presentQueue, &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        // 交换链需要重建（后续实现）
    }

    // 更新帧索引
    m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

// ============================================================
// cleanup()
// ============================================================
void VkEngine::cleanup() {
    vkDeviceWaitIdle(m_device);

    // Framebuffers
    for (auto framebuffer : m_swapChainFramebuffers) {
        vkDestroyFramebuffer(m_device, framebuffer, nullptr);
    }

    // Command Pool & Buffers
    if (m_commandPool != VK_NULL_HANDLE) {
        vkFreeCommandBuffers(m_device, m_commandPool,
                             static_cast<uint32_t>(m_commandBuffers.size()),
                             m_commandBuffers.data());
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
    }

    // Sync
    for (auto semaphore : m_imageAvailableSemaphores) {
        if (semaphore != VK_NULL_HANDLE) vkDestroySemaphore(m_device, semaphore, nullptr);
    }
    m_imageAvailableSemaphores.clear();

    for (auto semaphore : m_renderFinishedSemaphores) {
        if (semaphore != VK_NULL_HANDLE) vkDestroySemaphore(m_device, semaphore, nullptr);
    }
    m_renderFinishedSemaphores.clear();

    for (auto fence : m_inFlightFences) {
        if (fence != VK_NULL_HANDLE) vkDestroyFence(m_device, fence, nullptr);
    }
    m_inFlightFences.clear();

    // Render Objects（清理顶点缓冲）
    for (auto& obj : m_renderObjects) {
        if (obj.vertexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_device, obj.vertexBuffer, nullptr);
        }
        if (obj.vertexBufferMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_device, obj.vertexBufferMemory, nullptr);
        }
        if (obj.indexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_device, obj.indexBuffer, nullptr);
        }
        if (obj.indexBufferMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_device, obj.indexBufferMemory, nullptr);
        }
    }
    m_renderObjects.clear();

    // Pipelines
    for (auto& [type, pipeline] : m_pipelines) {
        if (pipeline != VK_NULL_HANDLE) vkDestroyPipeline(m_device, pipeline, nullptr);
    }
    m_pipelines.clear();

    // Pipeline Layouts
    for (auto& [type, layout] : m_pipelineLayouts) {
        if (layout != VK_NULL_HANDLE) vkDestroyPipelineLayout(m_device, layout, nullptr);
    }
    m_pipelineLayouts.clear();

    // Depth resources
    if (m_depthImageView != VK_NULL_HANDLE) vkDestroyImageView(m_device, m_depthImageView, nullptr);
    if (m_depthImage != VK_NULL_HANDLE) vkDestroyImage(m_device, m_depthImage, nullptr);
    if (m_depthImageMemory != VK_NULL_HANDLE) vkFreeMemory(m_device, m_depthImageMemory, nullptr);

    // Image Views
    for (auto imageView : m_swapChainImageViews) {
        vkDestroyImageView(m_device, imageView, nullptr);
    }

    // Render Pass
    if (m_mainRenderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(m_device, m_mainRenderPass, nullptr);
    }

    // SwapChain
    if (m_swapChain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(m_device, m_swapChain, nullptr);
    }

    // Device
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
        vkDestroyDevice(m_device, nullptr);
    }

    // Surface
    if (m_surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    }
    std::cout << "[VkEngine] Surface destroyed\n";

    // Instance
    if (m_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_instance, nullptr);
    }
    std::cout << "[VkEngine] Instance destroyed\n";
}

} // namespace VulkanEngine
