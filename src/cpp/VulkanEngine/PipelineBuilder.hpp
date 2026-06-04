#pragma once

#include "Common.hpp"
#include <string>
#include <vector>
#include <functional>

namespace VulkanEngine {

// ============================================================
// PipelineBuilder — 构建者模式创建 VkGraphicsPipeline
//
// 用法：
//   PipelineBuilder builder(device, renderPass, swapChainExtent);
//   builder.setShaders("shaders/opaque.vert.spv", "shaders/opaque.frag.spv")
//          .setVertexInput(Vertex::getBindingDescription(), Vertex::getAttributeDescriptions())
//          .setTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
//          .setCullMode(VK_CULL_MODE_BACK_BIT)
//          .setDepthTest(VK_TRUE, VK_COMPARE_OP_LESS, VK_TRUE)
//          .setBlendingOpaque()
//          .build(graphicsPipeline, pipelineLayout);
// ============================================================

class PipelineBuilder {
public:
    // 构造函数：设置不变的依赖项
    PipelineBuilder(
        VkDevice device,
        VkRenderPass renderPass,
        VkExtent2D swapChainExtent
    );

    // ---- 链式设置方法 ----

    // 着色器（必须设置）
    PipelineBuilder& setShaders(
        const std::string& vertShaderPath,
        const std::string& fragShaderPath
    );

    // 顶点输入（必须设置）
    PipelineBuilder& setVertexInput(
        const VkVertexInputBindingDescription& bindingDesc,
        const std::vector<VkVertexInputAttributeDescription>& attributeDescs
    );

    // 输入装配拓扑
    PipelineBuilder& setTopology(VkPrimitiveTopology topology);

    // 光栅化
    PipelineBuilder& setPolygonMode(VkPolygonMode mode);
    PipelineBuilder& setCullMode(VkCullModeFlags cullMode);
    PipelineBuilder& setFrontFace(VkFrontFace frontFace);
    PipelineBuilder& setLineWidth(float width);

    // 深度/模板测试
    PipelineBuilder& setDepthTest(
        VkBool32 depthTestEnable,
        VkCompareOp depthCompareOp,
        VkBool32 depthWriteEnable
    );

    // 颜色混合模式（封装常用模式）
    PipelineBuilder& setBlendingOpaque();       // 不透明：blendEnable = VK_FALSE
    PipelineBuilder& setBlendingAlphaBlend();   // 透明混合：alpha blending
    PipelineBuilder& setBlendingAdditive();     // 叠加混合

    // 描述符集布局（可选）
    PipelineBuilder& setDescriptorSetLayout(VkDescriptorSetLayout layout);

    // 动态状态（可选）
    PipelineBuilder& setDynamicStates(const std::vector<VkDynamicState>& dynamicStates);

    // ---- 构建 ----
    // 构建管线。pipelineLayout 如果为 VK_NULL_HANDLE 则内部创建，否则使用传入的
    void build(VkPipeline& outPipeline, VkPipelineLayout& outPipelineLayout);

    // 销毁内部创建的着色器模块（build 后调用）
    void cleanup(VkDevice device);

private:
    VkDevice m_device;
    VkRenderPass m_renderPass;
    VkExtent2D m_swapChainExtent;

    // 着色器
    std::string m_vertPath;
    std::string m_fragPath;
    VkShaderModule m_vertModule = VK_NULL_HANDLE;
    VkShaderModule m_fragModule = VK_NULL_HANDLE;

    // 顶点输入
    VkVertexInputBindingDescription m_bindingDesc{};
    std::vector<VkVertexInputAttributeDescription> m_attributeDescs;

    // 输入装配
    VkPrimitiveTopology m_topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // 光栅化
    VkPolygonMode m_polygonMode = VK_POLYGON_MODE_FILL;
    VkCullModeFlags m_cullMode = VK_CULL_MODE_BACK_BIT;
    VkFrontFace m_frontFace = VK_FRONT_FACE_CLOCKWISE;
    float m_lineWidth = 1.0f;

    // 深度
    VkBool32 m_depthTestEnable = VK_FALSE;
    VkCompareOp m_depthCompareOp = VK_COMPARE_OP_LESS;
    VkBool32 m_depthWriteEnable = VK_FALSE;

    // 混合
    VkBool32 m_blendEnable = VK_FALSE;
    VkBlendFactor m_srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    VkBlendFactor m_dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
    VkBlendOp m_colorBlendOp = VK_BLEND_OP_ADD;
    VkBlendFactor m_srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    VkBlendFactor m_dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    VkBlendOp m_alphaBlendOp = VK_BLEND_OP_ADD;

    // 描述符
    VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;

    // 动态状态
    std::vector<VkDynamicState> m_dynamicStates;

    // 内部标志
    bool m_shadersSet = false;
    bool m_vertexInputSet = false;
};

} // namespace VulkanEngine
