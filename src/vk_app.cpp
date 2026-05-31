#include "vk_app.hpp"
#include <iostream>
#include <vector>

// 验证层名称（调试用）
const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

// NDEBUG 是 C++ 标准宏，等价于 Release 版本
#ifdef NDEBUG 
    constexpr bool enableValidationLayers=false;
#else
    constexpr bool enableValidationLayers=true;
#endif

// instance impl
bool VkApp::checkValidationLayerSupport() {
    // 01: 查询所有可用的验证层
    uint32_t layerCount; // 先获取count
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    // 02: 检查我们需要的验证层是否在可用列表中。所有的都要可用
    for (const char* layerName : validationLayers) {
        bool layerFound = false;
        for (const auto& layerProperties : availableLayers) {
            if (strcmp(layerName, layerProperties.layerName) == 0) {
                layerFound = true;
                break;
            }
        }
        if (!layerFound) {
            std::cerr<<"[WARNING]: 所需的验证层 "+std::string(layerName)+" 不存在!"<<std::endl;
            return false;
        }
    }
    return true;
}

void VkApp::createInstance() {
    // 03: 检查验证层是否可用
    if (enableValidationLayers && !checkValidationLayerSupport()) {
        throw std::runtime_error("Validation layers requested but not available");
    }

    // 04: 填写应用信息
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; // 每个vulkan结构体都要告诉vk自己是什么类型的
    appInfo.pApplicationName = "Vulkan Practice";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "No Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    // 05: 填写 Instance 创建信息
    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    // 06: 获取 GLFW 需要的扩展
    // vk 是跨平台的，它不知道什么是窗口，因此通过wsi（一个扩展）与窗口交互，glfw就是用这个扩展来创建对应的surface
    // 用glfw来创建surface保持了跨平台的特性
    // 这个函数是专门用于get vk的扩展的，可以说，glfw原生支持vk
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions;
    glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

    #ifndef NDEBUG
        /*
            在我的平台上的结果
            Available glfwExtensions are:
                VK_KHR_surface
                VK_KHR_win32_surface
            end of Available glfwExtensions
        */
        std::cout<<"Available glfwExtensions are:\n";
        for(int i=0;i<glfwExtensionCount;i++){
            std::cout<<"    "<<glfwExtensions[i]<<std::endl;
        }
        std::cout<<"end of Available glfwExtensions"<<std::endl;
    #endif

    createInfo.enabledExtensionCount = glfwExtensionCount; // 挂载扩展
    createInfo.ppEnabledExtensionNames = glfwExtensions;

    // 07: 启用验证层
    if (enableValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    } else {
        createInfo.enabledLayerCount = 0;
    }

    // 08: 创建 Instance
    VkResult result = vkCreateInstance(&createInfo, nullptr, &m_instance);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create Vulkan instance");
    }

    std::cout << "Vulkan instance created successfully" << std::endl;
}

// surface impl
void VkApp::createSurface() {
    // 01: 使用 GLFW 创建 Vulkan 表面
    // 在这之前
    VkResult result = glfwCreateWindowSurface(
        m_instance,
        m_window.getGLFWWindow(),
        nullptr,
        &m_surface
    );

    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create window surface");
    }

    std::cout << "Window surface created successfully" << std::endl;
}

VkApp::VkApp(Window& window) : m_window(window) {
    initVulkan();
}

VkApp::~VkApp() {
    cleanup();
}

void VkApp::initVulkan() {
    createInstance();
    createSurface();
    // 后续 Part 会添加更多初始化步骤
}

void VkApp::cleanup() {
    // 注意清理顺序：先销毁 Surface，再销毁 Instance
    // 因为 Surface 是 Instance 级别的对象
    if (m_surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    }
    std::cout<<"Vulkan surface destroyed successfully\n";
    if (m_instance != VK_NULL_HANDLE) {
        vkDestroyInstance(m_instance, nullptr);
    }
    std::cout<<"Vulkan instance destroyed successfully\n";
}

void VkApp::draw() {
    // Part 4 开始实现
}