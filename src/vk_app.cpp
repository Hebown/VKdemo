#include "vk_app.hpp"
#include <iostream>
#include <vector>

// 验证层名称（调试用）
const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

const std::vector<const char*> m_deviceExtensions = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME
}; // vk本身没有规定怎么把图形渲染到屏幕上，但是 khronos 提供了一系列扩展来完成这件事情，其中就包含交换链扩展。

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

// pdevice impl

QueueFamilyIndices VkApp::findQueueFamilies(VkPhysicalDevice device) {
    QueueFamilyIndices indices;

    // 01: 查询队列族数量
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    // 02: 获取队列族属性
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    // 03: 遍历队列族，找到图形队列和呈现队列
    int i = 0;
    for (const auto& queueFamily : queueFamilies) {
        // 检查是否支持图形操作
        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            indices.graphicsFamily = i;
        }

        // 检查是否支持呈现到我们的 Surface
        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_surface, &presentSupport);
        if (presentSupport) {
            indices.presentFamily = i;
        }

        // 如果两个都找到了，提前退出
        if (indices.isComplete()) {
            break;
        }
        i++;
    }

    return indices;
}

bool VkApp::checkDeviceExtensionSupport(VkPhysicalDevice device) {
    // 04: 枚举设备支持的扩展
    uint32_t extensionCount;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    // 05: 检查我们需要的扩展是否都在支持列表中
    std::set<std::string> requiredExtensions(
        m_deviceExtensions.begin(), m_deviceExtensions.end()
    ); // 用迭代器范围构造出一个set

    for (const auto& extension : availableExtensions) {
        requiredExtensions.erase(extension.extensionName);
    }

    return requiredExtensions.empty();  // 如果 set 为空，说明所有扩展都支持
}

bool VkApp::isDeviceSuitable(VkPhysicalDevice device) {
    // 06: 检查队列族
    QueueFamilyIndices indices = findQueueFamilies(device);

    // 07: 检查扩展支持
    // 我们要让 vk 来管理交换链
    bool extensionsSupported = checkDeviceExtensionSupport(device);

    // 08: 如果扩展支持，检查交换链是否足够
    // 注意：这里我们只检查扩展支持，不检查交换链细节
    // 交换链的详细检查将在 Part 3 进行

    return indices.isComplete() && extensionsSupported;
}

void VkApp::pickPhysicalDevice() {
    // 09: 枚举所有物理设备
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);

    if (deviceCount == 0) {
        throw std::runtime_error("Failed to find GPUs with Vulkan support");
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());

    // 10: 选择第一个合适的设备
    for (const auto& device : devices) {
        if (isDeviceSuitable(device)) {
            m_physicalDevice = device;
            break;
        }
    }

    if (m_physicalDevice == VK_NULL_HANDLE) {
        throw std::runtime_error("Failed to find a suitable GPU");
    }

    // 11: 打印设备信息
    VkPhysicalDeviceProperties deviceProperties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &deviceProperties);
    std::cout << "Selected GPU: " << deviceProperties.deviceName << std::endl;
}

// device impl
void VkApp::createLogicalDevice() {
    // 01: 获取队列族索引
    QueueFamilyIndices indices = findQueueFamilies(m_physicalDevice);

    // 02: 为每个唯一的队列族创建 VkDeviceQueueCreateInfo
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    std::set<uint32_t> uniqueQueueFamilies = {
        indices.graphicsFamily.value(),
        indices.presentFamily.value()
    };

    float queuePriority = 1.0f;
    for (uint32_t queueFamily : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = queueFamily;
        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(queueCreateInfo);
    }

    // 03: 指定设备特性（目前不需要特殊特性）
    VkPhysicalDeviceFeatures deviceFeatures{};

    // 04: 填写设备创建信息
    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(m_deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = m_deviceExtensions.data();

    // 05: 设备级别的验证层（Vulkan 1.1+ 已废弃，但为了兼容性保留）
    if (enableValidationLayers) {
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    } else {
        createInfo.enabledLayerCount = 0;
    }

    // 06: 创建逻辑设备
    VkResult result = vkCreateDevice(m_physicalDevice, &createInfo, nullptr, &m_device);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create logical device");
    }

    // 07: 获取队列句柄
    vkGetDeviceQueue(m_device, indices.graphicsFamily.value(), 0, &m_graphicsQueue);
    vkGetDeviceQueue(m_device, indices.presentFamily.value(), 0, &m_presentQueue);

    std::cout << "Logical device created successfully" << std::endl;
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
    pickPhysicalDevice();
    createLogicalDevice();
    std::cout << "Vulkan initialization complete!" << std::endl;
}

void VkApp::cleanup() {
    if (m_device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(m_device);
        vkDestroyDevice(m_device, nullptr);
    }
    // physical device 不需要destroy，因为它是展示的，是在橱窗中的，我们只需要看，不需要存储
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