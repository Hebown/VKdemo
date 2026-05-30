#include "vk_app.hpp"
#include <iostream>

VkApp::VkApp(Window& window) : m_window(window) {
    initVulkan();
}

VkApp::~VkApp() {
    cleanup();
}

void VkApp::initVulkan() {
    // Part 2 开始实现
    std::cout << "Vulkan initialization will be implemented in Part 2" << std::endl;
}

void VkApp::cleanup() {
    // Part 2 开始实现
    std::cout << "Vulkan cleanup will be implemented in Part 2" << std::endl;
}

void VkApp::draw() {
    // Part 4 开始实现
}