#include "PipelineBuilder.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cassert>

namespace VulkanEngine {

// ============================================================
// 辅助函数：读取 SPIR-V 文件
// ============================================================
static std::vector<char> readFileInternal(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("[PipelineBuilder] Failed to open shader file: " + filename);
    }
    size_t fileSize = (size_t)file.tellg();
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    file.close();
    return buffer;
}

static VkShaderModule createShaderModuleInternal(VkDevice device, const std::vector<char>& code) {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule;
    VkResult result = vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("[PipelineBuilder] Failed to create shader module");
    }
    return shaderModule;
}

// ============================================================
// PipelineBuilder 实现
// ============================================================

PipelineBuilder::PipelineBuilder(
    VkDevice device,
    VkRenderPass renderPass,
    VkExtent2D swapChainExtent)
    : m_device(device)
    , m_renderPass(renderPass)
    , m_swapChainExtent(swapChainExtent) {
}

// ---- 着色器 ----

PipelineBuilder& PipelineBuilder::setShaders(
    const std::string& vertShaderPath,
    const std::string& fragShaderPath) {
    m_vertPath = vertShaderPath;
    m_fragPath = fragShaderPath;
    m_shadersSet = true;
    return *this;
}

// ---- 顶点输入 ----

PipelineBuilder& PipelineBuilder::setVertexInput(
    const VkVertexInputBindingDescription& bindingDesc,
    const std::vector<VkVertexInputAttributeDescription>& attributeDescs) {
    m_bindingDesc = bindingDesc;
    m_attributeDescs = attributeDescs;
    m_vertexInputSet = true;
    return *this;
}

// ---- 输入装配 ----

PipelineBuilder& PipelineBuilder::setTopology(VkPrimitiveTopology topology) {
    m_topology = topology;
    return *this;
}

// ---- 光栅化 ----

PipelineBuilder& PipelineBuilder::setPolygonMode(VkPolygonMode mode) {
    m_polygonMode = mode;
    return *this;
}

PipelineBuilder& PipelineBuilder::setCullMode(VkCullModeFlags cullMode) {
    m_cullMode = cullMode;
    return *this;
}

PipelineBuilder& PipelineBuilder::setFrontFace(VkFrontFace frontFace) {
    m_frontFace = frontFace;
    return *this;
}

PipelineBuilder& PipelineBuilder::setLineWidth(float width) {
    m_lineWidth = width;
    return *this;
}

// ---- 深度 ----

PipelineBuilder& PipelineBuilder::setDepthTest(
    VkBool32 depthTestEnable,
    VkCompareOp depthCompareOp,
    VkBool32 depthWriteEnable) {
    m_depthTestEnable = depthTestEnable;
    m_depthCompareOp = depthCompareOp;
    m_depthWriteEnable = depthWriteEnable;
    return *this;
}

// ---- 混合模式 ----

PipelineBuilder& PipelineBuilder::setBlendingOpaque() {
    m_blendEnable = VK_FALSE;
    return *this;
}

PipelineBuilder& PipelineBuilder::setBlendingAlphaBlend() {
    m_blendEnable = VK_TRUE;
    m_srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    m_dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    m_colorBlendOp = VK_BLEND_OP_ADD;
    m_srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    m_dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    m_alphaBlendOp = VK_BLEND_OP_ADD;
    return *this;
}

PipelineBuilder& PipelineBuilder::setBlendingAdditive() {
    m_blendEnable = VK_TRUE;
    m_srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    m_dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
    m_colorBlendOp = VK_BLEND_OP_ADD;
    m_srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    m_dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    m_alphaBlendOp = VK_BLEND_OP_ADD;
    return *this;
}

// ---- 描述符 ----

PipelineBuilder& PipelineBuilder::setDescriptorSetLayout(VkDescriptorSetLayout layout) {
    m_descriptorSetLayout = layout;
    return *this;
}

// ---- 动态状态 ----

PipelineBuilder& PipelineBuilder::setDynamicStates(const std::vector<VkDynamicState>& dynamicStates) {
    m_dynamicStates = dynamicStates;
    return *this;
}

// ---- 构建 ----

void PipelineBuilder::build(VkPipeline& outPipeline, VkPipelineLayout& outPipelineLayout) {
    if (!m_shadersSet) {
        throw std::runtime_error("[PipelineBuilder] Shaders not set! Call setShaders() first.");
    }
    if (!m_vertexInputSet) {
        throw std::runtime_error("[PipelineBuilder] Vertex input not set! Call setVertexInput() first.");
    }

    // 1. 创建着色器模块
    auto vertCode = readFileInternal(m_vertPath);
    auto fragCode = readFileInternal(m_fragPath);
    m_vertModule = createShaderModuleInternal(m_device, vertCode);
    m_fragModule = createShaderModuleInternal(m_device, fragCode);

    // 2. 着色器阶段
    VkPipelineShaderStageCreateInfo vertStageInfo{};
    vertStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertStageInfo.module = m_vertModule;
    vertStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragStageInfo{};
    fragStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStageInfo.module = m_fragModule;
    fragStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertStageInfo, fragStageInfo };

    // 3. 顶点输入
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &m_bindingDesc;
    vertexInputInfo.vertexAttributeDescriptionCount =
        static_cast<uint32_t>(m_attributeDescs.size());
    vertexInputInfo.pVertexAttributeDescriptions = m_attributeDescs.data();

    // 4. 输入装配
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = m_topology;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    // 5. 视口
    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)m_swapChainExtent.width;
    viewport.height = (float)m_swapChainExtent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = m_swapChainExtent;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    // 6. 光栅化
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = m_polygonMode;
    rasterizer.lineWidth = m_lineWidth;
    rasterizer.cullMode = m_cullMode;
    rasterizer.frontFace = m_frontFace;
    rasterizer.depthBiasEnable = VK_FALSE;

    // 7. 多重采样
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // 8. 深度/模板
    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = m_depthTestEnable;
    depthStencil.depthWriteEnable = m_depthWriteEnable;
    depthStencil.depthCompareOp = m_depthCompareOp;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    // 9. 颜色混合
    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = m_blendEnable;
    colorBlendAttachment.srcColorBlendFactor = m_srcColorBlendFactor;
    colorBlendAttachment.dstColorBlendFactor = m_dstColorBlendFactor;
    colorBlendAttachment.colorBlendOp = m_colorBlendOp;
    colorBlendAttachment.srcAlphaBlendFactor = m_srcAlphaBlendFactor;
    colorBlendAttachment.dstAlphaBlendFactor = m_dstAlphaBlendFactor;
    colorBlendAttachment.alphaBlendOp = m_alphaBlendOp;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    // 10. 动态状态
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(m_dynamicStates.size());
    dynamicState.pDynamicStates = m_dynamicStates.data();

    // 11. 管线布局
    if (outPipelineLayout == VK_NULL_HANDLE) {
        VkPipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

        VkDescriptorSetLayout layouts[1] = { m_descriptorSetLayout };
        if (m_descriptorSetLayout != VK_NULL_HANDLE) {
            layoutInfo.setLayoutCount = 1;
            layoutInfo.pSetLayouts = layouts;
        } else {
            layoutInfo.setLayoutCount = 0;
            layoutInfo.pSetLayouts = nullptr;
        }
        layoutInfo.pushConstantRangeCount = 0;
        layoutInfo.pPushConstantRanges = nullptr;

        VkResult result = vkCreatePipelineLayout(m_device, &layoutInfo, nullptr, &outPipelineLayout);
        if (result != VK_SUCCESS) {
            throw std::runtime_error("[PipelineBuilder] Failed to create pipeline layout");
        }
    }

    // 12. 创建管线
    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = m_dynamicStates.empty() ? nullptr : &dynamicState;
    pipelineInfo.layout = outPipelineLayout;
    pipelineInfo.renderPass = m_renderPass;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
    pipelineInfo.basePipelineIndex = -1;

    VkResult result = vkCreateGraphicsPipelines(
        m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &outPipeline
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("[PipelineBuilder] Failed to create graphics pipeline");
    }

    std::cout << "[PipelineBuilder] Pipeline created successfully" << std::endl;
}

void PipelineBuilder::cleanup(VkDevice device) {
    if (m_vertModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device, m_vertModule, nullptr);
        m_vertModule = VK_NULL_HANDLE;
    }
    if (m_fragModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device, m_fragModule, nullptr);
        m_fragModule = VK_NULL_HANDLE;
    }
}

} // namespace VulkanEngine
