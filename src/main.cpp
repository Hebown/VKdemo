#include "window.hpp"
#include "vk_app.hpp"
#include <iostream>

int main() {
    try {
        // 01: 创建窗口
        Window window(800, 600, "Vulkan Practice - Part 1");

        // 02: 初始化 Vulkan 应用
        VkApp app(window);

        // 03: 主循环
        while (!window.shouldClose()) {
            window.pollEvents();
            app.draw();
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwTerminate();

    return EXIT_SUCCESS;
}