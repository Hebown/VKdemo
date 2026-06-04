#pragma once

#include <optional>
#include <set>
#include <string>
#include <vector>
#include <array>
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>

#include <vulkan/vulkan.h>

struct GLFWwindow;

namespace VulkanEngine {

// ============================================================
// 队列族索引
// ============================================================
struct QueueFamilyIndices {
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() const {
        return graphicsFamily.has_value() && presentFamily.has_value();
    }
};

// ============================================================
// SwapChain 支持查询
// ============================================================
struct SwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR> presentModes;
};

// ============================================================
// 顶点格式定义（保持聚合类型，方便初始化列表）
// ============================================================

// --- VertexPosColor: 位置(3D) + 颜色(RGB) ---
struct VertexPosColor {
    glm::vec3 position;
    glm::vec4 color;

    static VkVertexInputBindingDescription getBindingDescription();
    static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions();
};

// --- VertexPosColorNormalUV: 位置(3D) + 颜色 + 法线 + UV ---
struct VertexPosColorNormalUV {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 uv;

    static VkVertexInputBindingDescription getBindingDescription();
    static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescriptions();
};

// --- VertexPosUV: 位置(3D) + UV (用于 UI/全屏四边形) ---
struct VertexPosUV {
    glm::vec3 position;
    glm::vec2 uv;

    static VkVertexInputBindingDescription getBindingDescription();
    static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions();
};

// ============================================================
// 渲染物体描述
// ============================================================
struct RenderObject {
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
    uint32_t vertexCount = 0;

    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;
    uint32_t indexCount = 0;
    bool hasIndices = false;

    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
};

// ============================================================
// 管线类型枚举（方便管理）
// ============================================================
enum class PipelineType {
    Opaque,        // 不透明物体（深度测试+写入）
    Transparent,   // 透明物体（深度测试+混合）
    UI,            // UI 元素（无深度，正交）
    Count          // 用于数组大小
};

// ============================================================
// 全局常量
// ============================================================
extern const std::vector<const char*> validationLayers;
extern const std::vector<const char*> deviceExtensions;

#ifdef NDEBUG
    inline constexpr bool enableValidationLayers = false;
#else
    inline constexpr bool enableValidationLayers = true;
#endif

} // namespace VulkanEngine
