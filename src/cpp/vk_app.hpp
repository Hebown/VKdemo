#pragma once

#include "window.hpp"
#include <optional>
#include <set>
#include <string>
#include <vector>
#include <glm/glm.hpp>

// === 队列族索引结构体 ===
struct QueueFamilyIndices {
    // 为了检查GPU是否支持各种 vk 需要的操作
    // 比如 vulkan 本身、图形命令、数据传输
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() const {
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

// === SwapChain 查询结构体 ===
struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

struct Vertex{
    glm::vec2 position;
    glm::vec3 color;

    static VkVertexInputBindingDescription getBindingDescription();
    static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions();
};

class VkApp {
public:
    VkApp(Window& window);
    ~VkApp();

    // 禁止拷贝
    VkApp(const VkApp&) = delete;
    VkApp& operator=(const VkApp&) = delete;

    // 渲染一帧
    void draw();

private:
    Window& m_window;
    
    // Vulkan 核心对象
    VkInstance m_instance = VK_NULL_HANDLE;

    VkSurfaceKHR m_surface = VK_NULL_HANDLE;

    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;

    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_graphicsQueue=VK_NULL_HANDLE;
    VkQueue m_presentQueue=VK_NULL_HANDLE;

    VkSwapchainKHR m_swapChain=VK_NULL_HANDLE;
    std::vector<VkImage> m_swapChainImages;
    std::vector<VkImageView> m_swapChainImageViews;
    VkFormat m_swapChainImageFormat;
    VkExtent2D m_swapChainExtent;

    VkRenderPass m_renderPass = VK_NULL_HANDLE;
    
    std::vector<VkFramebuffer> m_swapChainFramebuffers;

    VkCommandPool m_commandPool;
    std::vector<VkCommandBuffer> m_commandBuffers;

    static constexpr int MAX_FRAMES_IN_FLIGHT=2;
    size_t m_currentFrame=0;
    // 同步对象数组，每个帧用一个
    std::vector<VkSemaphore> m_imageAvailableSemaphores;
    std::vector<VkSemaphore> m_renderFinishedSemaphores;
    std::vector<VkFence> m_inFlightFences;

    VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
    VkPipeline m_graphicsPipeline = VK_NULL_HANDLE;

    std::vector<Vertex> m_vertices = {
        {{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},  // 左下：红色
        {{ 0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},  // 右下：绿色
        {{ 0.0f,  0.5f}, {0.0f, 0.0f, 1.0f}},  // 顶部：蓝色
    };

    VkBuffer m_vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory m_vertexBufferMemory = VK_NULL_HANDLE;

    // ... 更多对象将在后续 Part 添加

    // instance related
    void createInstance();
    bool checkValidationLayerSupport();
    // surface related
    // 为什么 Surface 要在 Physical Device 之前创建？
    // 因为选择 Physical Device 时，我们需要检查它是否支持呈现（present）到这个 Surface。如果不支持，这个 GPU 就不能用。
    void createSurface();

    // pDevice related
    void pickPhysicalDevice();
    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
    bool isDeviceSuitable(VkPhysicalDevice device);
    bool checkDeviceExtensionSupport(VkPhysicalDevice device);

    // device related
    void createLogicalDevice();

    // SwapChain related
    void createSwapChain();
    SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(
        const std::vector<VkSurfaceFormatKHR>& availableFormats);
    VkPresentModeKHR chooseSwapPresentMode(
        const std::vector<VkPresentModeKHR>& availablePresentModes);
    VkExtent2D chooseSwapExtent(
        const VkSurfaceCapabilitiesKHR& capabilities,
        GLFWwindow* window);

    // imageView related
    void createImageViews();

    // renderPass related
    void createRenderPass();

    // framebuffer related
    void createFramebuffers();

    // cmdBuffer related
    void createCommandPool();
    void createCommandBuffers();
    void recordCommandBuffer(uint32_t imageIndex);

    // sync related
    void createSyncObjects();
    void drawFrame();

    // shaders related
    static std::vector<char> readFile(const std::string& filename);
    VkShaderModule createShaderModule(const std::vector<char>& code);

    // pipeline related
    void createPipelineLayout();
    void createGraphicsPipeline();

    // vertexBuffer related
    void createVertexBuffer();
    void createBuffer(
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkBuffer& buffer,
        VkDeviceMemory& bufferMemory);
    void copyBuffer(
        VkBuffer srcBuffer, 
        VkBuffer dstBuffer, 
        VkDeviceSize size);
    uint32_t findMemoryType(
        uint32_t typeFilter, 
        VkMemoryPropertyFlags properties);

    // 初始化函数（后续 Part 实现）
    void initVulkan();
    void cleanup();
};