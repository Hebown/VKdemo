#include "window.hpp"
#include "VulkanEngine/VkEngine.hpp"
#include "VulkanEngine/Buffer.hpp"
#include <iostream>
#include <memory>

int main() {
    try {
        // 01: 创建窗口
        Window window(800, 600, "Vulkan Practice");

        // 02: 初始化 VulkanEngine
        VulkanEngine::VkEngine engine(window.getGLFWWindow(), 800, 600);

        // ============================================================
        // 03: 创建渲染物体
        // ============================================================

        // --- 物体 1: 不透明三角形（使用 Opaque Pipeline） ---
        {
            std::vector<VulkanEngine::VertexPosColor> vertices;
            vertices.resize(3);
            vertices[0] = {{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f}};
            vertices[1] = {{ 0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f, 1.0f}};
            vertices[2] = {{ 0.0f,  0.5f, 0.0f}, {0.0f, 0.0f, 1.0f, 1.0f}};

            VulkanEngine::RenderObject obj;
            obj.vertexCount = static_cast<uint32_t>(vertices.size());
            obj.pipeline = engine.getPipeline(VulkanEngine::PipelineType::Opaque);
            obj.pipelineLayout = engine.getPipelineLayout(VulkanEngine::PipelineType::Opaque);

            VulkanEngine::createVertexBufferForObject(
                engine.getPhysicalDevice(), engine.getDevice(),
                engine.getGraphicsQueue(), engine.getCommandPool(),
                vertices, obj.vertexBuffer, obj.vertexBufferMemory
            );

            engine.addRenderObject(obj);
            std::cout << "[Main] Added opaque triangle" << std::endl;
        }

        // --- 物体 2: 透明四边形（使用 Transparent Pipeline） ---
        {
            std::vector<VulkanEngine::VertexPosColor> vertices;
            vertices.resize(4);
            vertices[0] = {{-0.8f, -0.8f, 0.0f}, {0.0f, 1.0f, 1.0f, 0.3f}};
            vertices[1] = {{ 0.8f, -0.8f, 0.0f}, {1.0f, 0.0f, 1.0f, 0.3f}};
            vertices[2] = {{ 0.8f,  0.8f, 0.0f}, {1.0f, 1.0f, 0.0f, 0.3f}};
            vertices[3] = {{-0.8f,  0.8f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.3f}};

            std::vector<uint32_t> indices = {0, 1, 2, 2, 3, 0};

            VulkanEngine::RenderObject obj;
            obj.vertexCount = static_cast<uint32_t>(vertices.size());
            obj.indexCount = static_cast<uint32_t>(indices.size());
            obj.hasIndices = true;
            obj.pipeline = engine.getPipeline(VulkanEngine::PipelineType::Transparent);
            obj.pipelineLayout = engine.getPipelineLayout(VulkanEngine::PipelineType::Transparent);

            VulkanEngine::createVertexBufferForObject(
                engine.getPhysicalDevice(), engine.getDevice(),
                engine.getGraphicsQueue(), engine.getCommandPool(),
                vertices, obj.vertexBuffer, obj.vertexBufferMemory
            );

            VulkanEngine::createIndexBufferForObject(
                engine.getPhysicalDevice(), engine.getDevice(),
                engine.getGraphicsQueue(), engine.getCommandPool(),
                indices, obj.indexBuffer, obj.indexBufferMemory
            );

            engine.addRenderObject(obj);
            std::cout << "[Main] Added transparent quad" << std::endl;
        }

        // 04: 主循环
        while (!window.shouldClose()) {
            window.pollEvents();
            engine.draw();
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
