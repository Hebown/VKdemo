#pragma once

#include "Common.hpp"
#include <vector>
#include <unordered_map>
#include <memory>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace VulkanEngine {

// ============================================================
// VkEngine — Vulkan 引擎主类
//
// 职责：
//   1. 管理 Vulkan 生命周期（Instance, Device, SwapChain...）
//   2. 持有多个 Pipeline（通过 PipelineBuilder 创建）
//   3. 持有多个 RenderObject（每个物体有自己的 Buffer + Pipeline）
//   4. 提供 draw() 接口，遍历所有 RenderObject 并绘制
// ============================================================
class VkEngine {
public:
    VkEngine(GLFWwindow* window, int width, int height);
    ~VkEngine();

    // 禁止拷贝
    VkEngine(const VkEngine&) = delete;
    VkEngine& operator=(const VkEngine&) = delete;

    // ============================================================
    // 用户接口
    // ============================================================

    // 渲染一帧
    void draw();

    // 添加一个 RenderObject（返回其 ID，可用于后续操作）
    size_t addRenderObject(const RenderObject& obj);

    // 获取所有 RenderObject 的引用（供外部修改）
    std::vector<RenderObject>& getRenderObjects() { return m_renderObjects; }

    // ============================================================
    // Getter（供外部扩展使用）
    // ============================================================
    VkDevice getDevice() const { return m_device; }
    VkPhysicalDevice getPhysicalDevice() const { return m_physicalDevice; }
    VkInstance getInstance() const { return m_instance; }
    VkSurfaceKHR getSurface() const { return m_surface; }
    VkQueue getGraphicsQueue() const { return m_graphicsQueue; }
    VkQueue getPresentQueue() const { return m_presentQueue; }
    VkCommandPool getCommandPool() const { return m_commandPool; }
    VkRenderPass getMainRenderPass() const { return m_mainRenderPass; }
    VkExtent2D getSwapChainExtent() const { return m_swapChainExtent; }
    VkFormat getSwapChainImageFormat() const { return m_swapChainImageFormat; }
    VkFormat getDepthFormat() const { return m_depthFormat; }

    // 获取特定类型的 Pipeline
    VkPipeline getPipeline(PipelineType type) const;
    VkPipelineLayout getPipelineLayout(PipelineType type) const;

private:
    GLFWwindow* m_window;
    int m_width;
    int m_height;

    // ---- Vulkan 核心对象 ----
    VkInstance m_instance = VK_NULL_HANDLE;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_graphicsQueue = VK_NULL_HANDLE;
    VkQueue m_presentQueue = VK_NULL_HANDLE;

    // ---- SwapChain ----
    VkSwapchainKHR m_swapChain = VK_NULL_HANDLE;
    std::vector<VkImage> m_swapChainImages;
    std::vector<VkImageView> m_swapChainImageViews;
    VkFormat m_swapChainImageFormat;
    VkExtent2D m_swapChainExtent;

    // ---- 深度缓冲 ----
    VkFormat m_depthFormat;
    VkImage m_depthImage = VK_NULL_HANDLE;
    VkDeviceMemory m_depthImageMemory = VK_NULL_HANDLE;
    VkImageView m_depthImageView = VK_NULL_HANDLE;

    // ---- RenderPass ----
    VkRenderPass m_mainRenderPass = VK_NULL_HANDLE;  // 颜色 + 深度

    // ---- Pipeline（通过 PipelineBuilder 创建） ----
    std::unordered_map<PipelineType, VkPipeline> m_pipelines;
    std::unordered_map<PipelineType, VkPipelineLayout> m_pipelineLayouts;

    // ---- Framebuffer ----
    std::vector<VkFramebuffer> m_swapChainFramebuffers;

    // ---- Command ----
    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> m_commandBuffers;

    // ---- Render Objects（要绘制的物体列表） ----
    std::vector<RenderObject> m_renderObjects;

    // ---- Sync ----
    static constexpr int MAX_FRAMES_IN_FLIGHT = 2;
    size_t m_currentFrame = 0;
    std::vector<VkSemaphore> m_imageAvailableSemaphores;
    std::vector<VkSemaphore> m_renderFinishedSemaphores;
    std::vector<VkFence> m_inFlightFences;

    // ============================================================
    // 初始化函数
    // ============================================================
    void initVulkan();
    void cleanup();

    void createDepthResources();
    void createPipelines();  // 使用 PipelineBuilder 创建所有管线
    void recordCommandBuffer(VkCommandBuffer cmdBuffer, uint32_t imageIndex);
};

} // namespace VulkanEngine
