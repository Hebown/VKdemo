#include "vk_app.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <vector>
#include <array>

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
    // 窗口只是一个空壳子，提供了和图像流交互的接口
    // 我们这里做的就是把窗口和渲染出来的结果联系起来，也就是给窗口以 surface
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
    // 交换链的详细检查在 querySwapChainSupport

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

// swapChain impl

// 配置各种swapchain的参数，包括图片格式、显示器怎么切换准备好的图片、配置交换链尺寸
// 图片格式指的是单个像素如何存储颜色，交换链尺寸则规定了分辨率。
// 选择最佳表面格式
VkSurfaceFormatKHR VkApp::chooseSwapSurfaceFormat(
    const std::vector<VkSurfaceFormatKHR>& availableFormats) {
    
    // 首选：B8G8R8A8_SRGB
    for (const auto& availableFormat : availableFormats) {
        if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
            availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            std::cout<<"[Surface] 使用 B8G8R8A8_SRGB 格式"<<std::endl;
            return availableFormat;
        }
    }
    
    std::cout<<"[Surface] 使用首个图片格式"<<std::endl;
    // 备选：返回第一个可用的
    return availableFormats[0];
}

// 选择最佳呈现模式
VkPresentModeKHR VkApp::chooseSwapPresentMode(
    const std::vector<VkPresentModeKHR>& availablePresentModes) {
    
    // 首选：邮箱模式（三缓冲，无撕裂，低延迟）
    for (const auto& availablePresentMode : availablePresentModes) {
        if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
            std::cout<<"[Surface] 使用邮箱模式"<<std::endl;
            return availablePresentMode;
        }
    }

    std::cout<<"[Surface] 使用 FIFO 模式"<<std::endl;
    // 备选：FIFO 模式（vsync，所有设备都支持）
    return VK_PRESENT_MODE_FIFO_KHR;
}

// 选择交换链尺寸
VkExtent2D VkApp::chooseSwapExtent(
    const VkSurfaceCapabilitiesKHR& capabilities,
    GLFWwindow* window) {
    
    // 如果 capabilities.currentExtent.width != UINT32_MAX，
    // 说明尺寸已经固定，直接返回
    if (capabilities.currentExtent.width != UINT32_MAX) {
        std::cout<<"[SwapChain] 使用固定尺寸"<<std::endl;
        return capabilities.currentExtent;
    }
    
    // 否则，我们需要自己选择尺寸
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    
    VkExtent2D actualExtent = {
        static_cast<uint32_t>(width),
        static_cast<uint32_t>(height)
    };
    
    // 限制在允许范围内
    actualExtent.width = std::clamp(
        actualExtent.width,
        capabilities.minImageExtent.width,
        capabilities.maxImageExtent.width
    );
    actualExtent.height = std::clamp(
        actualExtent.height,
        capabilities.minImageExtent.height,
        capabilities.maxImageExtent.height
    );
    std::cout<<"[SwapChain] 使用可变尺寸："
             <<"width = "   <<actualExtent.width<<", "
             <<"height = "  <<actualExtent.height<<std::endl;
    
    return actualExtent;
}

SwapChainSupportDetails VkApp::querySwapChainSupport(VkPhysicalDevice device) {
    SwapChainSupportDetails details;

    // 1. 查询 surface 能力
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, m_surface, &details.capabilities);

    // 2. 查询支持的 surface 格式
    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_surface, &formatCount, nullptr);
    if (formatCount != 0) {
        details.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_surface, &formatCount, details.formats.data());
    }

    // 3. 查询支持的呈现模式
    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_surface, &presentModeCount, nullptr);
    if (presentModeCount != 0) {
        details.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_surface, &presentModeCount, details.presentModes.data());
    }

    return details;
}

void VkApp::createSwapChain() {
    // 01: 查询交换链支持
    SwapChainSupportDetails swapChainSupport = 
        querySwapChainSupport(m_physicalDevice);

    // 02: 选择最佳设置
    VkSurfaceFormatKHR surfaceFormat = 
        chooseSwapSurfaceFormat(swapChainSupport.formats);
    VkPresentModeKHR presentMode = 
        chooseSwapPresentMode(swapChainSupport.presentModes);
    VkExtent2D extent = 
        chooseSwapExtent(swapChainSupport.capabilities, m_window.getGLFWWindow());

    // 03: 确定图像数量
    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
    std::cout<<"[CreateSwapChain] 最小图像数量为 "<<imageCount<<std::endl;
    // 确保不超过最大值（如果最大值不为 0）
    if (swapChainSupport.capabilities.maxImageCount > 0 && 
        imageCount > swapChainSupport.capabilities.maxImageCount) {
        imageCount = swapChainSupport.capabilities.maxImageCount;
    }

    // 04: 填写交换链创建信息
    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = m_surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;           // 非立体渲染
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;  // 用作颜色附着

    // 05: 处理队列族共享
    QueueFamilyIndices indices = findQueueFamilies(m_physicalDevice);
    uint32_t queueFamilyIndices[] = {
        indices.graphicsFamily.value(),
        indices.presentFamily.value()
    };

    if (indices.graphicsFamily != indices.presentFamily) {
        // 图形队列和呈现队列不同，需要并发访问
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        // 相同队列族，独占模式
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        createInfo.queueFamilyIndexCount = 0;
        createInfo.pQueueFamilyIndices = nullptr;
    }

    // 06: 其他设置
    createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;  // 裁剪被遮挡的像素
    createInfo.oldSwapchain = VK_NULL_HANDLE;  // 没有旧的交换链

    // 07: 创建交换链
    VkResult result = vkCreateSwapchainKHR(m_device, &createInfo, nullptr, &m_swapChain);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create swap chain");
    }

    // 08: 获取交换链图像
    vkGetSwapchainImagesKHR(m_device, m_swapChain, &imageCount, nullptr);
    m_swapChainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(m_device, m_swapChain, &imageCount, m_swapChainImages.data());

    // 09: 保存格式和尺寸
    m_swapChainImageFormat = surfaceFormat.format;
    m_swapChainExtent = extent;

    std::cout << "Swap chain created successfully (" 
              << imageCount << " images, "
              << extent.width << "x" << extent.height << ")" 
              << std::endl;
}

// imageView impl
void VkApp::createImageViews() {
    m_swapChainImageViews.resize(m_swapChainImages.size());

    for (size_t i = 0; i < m_swapChainImages.size(); i++) {
        // 01: 填写 ImageView 创建信息
        VkImageViewCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = m_swapChainImages[i];
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = m_swapChainImageFormat;

        // 02: 组件映射（RGBA 通道的映射方式）
        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        // 03: 子资源范围
        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        // 04: 创建 ImageView
        VkResult result = vkCreateImageView(
            m_device, &createInfo, nullptr, &m_swapChainImageViews[i]
        );
        if (result != VK_SUCCESS) {
            throw std::runtime_error("Failed to create image view");
        }
    }

    std::cout << "Image views created successfully (" 
              << m_swapChainImageViews.size() << " views)" 
              << std::endl;
}

// renderPass impl
void VkApp::createRenderPass() {
    // 01: 颜色附件描述
    // 这个结构体描述"一个颜色附件"（也就是交换链图像）
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = m_swapChainImageFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    // loadOp（加载操作）：开始渲染时怎么处理颜色数据
    // CLEAR = 清屏，把图像清成指定颜色
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    // storeOp（存储操作）：渲染结束后怎么处理颜色数据
    // STORE = 保留渲染结果
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    // stencilLoadOp / stencilStoreOp：模板缓冲的操作
    // 我们不用模板缓冲，所以 DONT_CARE
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    // initialLayout（初始布局）：图像在 RenderPass 开始前的状态
    // UNDEFINED = 不知道，也不关心
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    // finalLayout（最终布局）：图像在 RenderPass 结束后的状态
    // PRESENT_SRC_KHR = 用于呈现（显示到屏幕）
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    // 02: 颜色附件引用
    // 这个结构体告诉 GPU："在子通道中，附件 0 以什么布局使用"
    // 也就是如何解释附件
    VkAttachmentReference colorAttachmentRef{};
    // attachment：附件在附件数组中的索引
    // 我们只有一个附件，所以索引是 0
    colorAttachmentRef.attachment = 0;
    // layout：在子通道中，这个附件以什么布局使用
    // COLOR_ATTACHMENT_OPTIMAL = 作为颜色附着使用，也就是颜色结果
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    // 03: 子通道描述
    // 一个 RenderPass 可以包含多个子通道（subpass）
    // 我们目前只需要一个子通道
    VkSubpassDescription subpass{};
    // pipelineBindPoint：这个子通道使用什么管线
    // GRAPHICS = 图形管线（不是计算管线）
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    // colorAttachmentCount：颜色附件的数量
    subpass.colorAttachmentCount = 1;
    
    // pColorAttachments：指向颜色附件引用数组
    // 注意：这里的索引（0）对应片段着色器中的 layout(location=0)
    subpass.pColorAttachments = &colorAttachmentRef;
    // pDepthStencilAttachment：深度/模板附件
    // 我们暂时没有深度测试，所以设为 nullptr
    // 深度测试将在 Part 9 添加
    subpass.pDepthStencilAttachment = nullptr;
    // 04: 子通道依赖
    // 描述不同 SubPass 之间的次序
    // 我们需要告诉 GPU："在什么时候等待，在什么时候信号"
    VkSubpassDependency dependency{};
    // srcSubpass：源子通道
    // VK_SUBPASS_EXTERNAL = RenderPass 外部的操作
    // 也就是"在 RenderPass 开始之前"的操作
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    // dstSubpass：目标子通道
    // 0 = 第一个子通道（我们唯一的子通道）
    dependency.dstSubpass = 0;
    // srcStageMask：源阶段
    // 在 RenderPass 开始前，管线的哪个阶段需要完成？
    // COLOR_ATTACHMENT_OUTPUT_BIT = 颜色附着输出阶段
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    // srcAccessMask：源访问掩码
    // 在源阶段，GPU 在做什么操作？
    // 0 = 没有特定操作（我们不需要等待特定的内存访问完成）
    dependency.srcAccessMask = 0;
    // dstStageMask：目标阶段
    // 在子通道 0 中，管线的哪个阶段需要等待？
    // COLOR_ATTACHMENT_OUTPUT_BIT = 颜色附着输出阶段
    // 为什么？因为我们要确保在写入颜色之前，图像已经可用
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    // dstAccessMask：目标访问掩码
    // 在目标阶段，GPU 要做什么操作？
    // COLOR_ATTACHMENT_WRITE_BIT = 写入颜色附着
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    // 05: 创建 RenderPass
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = 1;           // 1 个颜色附件
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;              // 1 个子通道
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;           // 1 个依赖
    renderPassInfo.pDependencies = &dependency;
    VkResult result = vkCreateRenderPass(
        m_device, 
        &renderPassInfo, 
        nullptr, 
        &m_renderPass
    );
    
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create render pass");
    }

    std::cout << "Render pass created successfully" << std::endl;
}

// framebuffer impl
void VkApp::createFramebuffers() {
    // 01: 为每个交换链图像创建一个 Framebuffer
    m_swapChainFramebuffers.resize(m_swapChainImageViews.size());

    for (size_t i = 0; i < m_swapChainImageViews.size(); i++) {
        // 02: 附件数组
        // Framebuffer 需要知道它要绑定到哪些 ImageView
        // 我们目前只有一个颜色附件，所以数组大小为 1
        VkImageView attachments[] = {
            m_swapChainImageViews[i]  // 绑定到第 i 个交换链图像的 ImageView
        };

        // 03: 填写 Framebuffer 创建信息
        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        // renderPass：这个 Framebuffer 与哪个 RenderPass 兼容
        // 注意：Framebuffer 必须与 RenderPass 兼容
        // 兼容的意思是：附件的数量、格式、采样数必须匹配
        framebufferInfo.renderPass = m_renderPass;
        // attachmentCount：附件数量
        framebufferInfo.attachmentCount = 1;
        // pAttachments：指向附件数组
        framebufferInfo.pAttachments = attachments;
        // width / height：渲染区域的尺寸
        // 必须与交换链图像的尺寸一致
        framebufferInfo.width = m_swapChainExtent.width;
        framebufferInfo.height = m_swapChainExtent.height;
        // layers：图像层数（非立体渲染为 1）
        // 立体渲染就是指 VR 那些需求
        framebufferInfo.layers = 1;
        // 04: 创建 Framebuffer
        VkResult result = vkCreateFramebuffer(
            m_device, 
            &framebufferInfo, 
            nullptr, 
            &m_swapChainFramebuffers[i]
        );
        
        if (result != VK_SUCCESS) {
            throw std::runtime_error("Failed to create framebuffer");
        }
    }

    std::cout << "Framebuffers created successfully (" 
              << m_swapChainFramebuffers.size() << " framebuffers)" 
              << std::endl;
}

// cmd buffer impl
void VkApp::createCommandPool() {
    // 01: 获取图形队列族索引
    QueueFamilyIndices queueFamilyIndices = 
        findQueueFamilies(m_physicalDevice);

    // 02: 填写命令池创建信息
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

    // 03: 创建命令池
    VkResult result = vkCreateCommandPool(
        m_device, &poolInfo, nullptr, &m_commandPool
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create command pool");
    }

    std::cout << "Command pool created successfully" << std::endl;
}

void VkApp::createCommandBuffers() {
    // 01: 分配命令缓冲（每个交换链图像一个）
    m_commandBuffers.resize(m_swapChainImageViews.size());

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = m_commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = (uint32_t)m_commandBuffers.size();

    VkResult result = vkAllocateCommandBuffers(
        m_device, &allocInfo, m_commandBuffers.data()
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate command buffers");
    }

    std::cout << "Command buffers allocated successfully (" 
              << m_commandBuffers.size() << " buffers)" 
              << std::endl;
}

void VkApp::recordCommandBuffer(uint32_t imageIndex) {
    // 01: 开始录制
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = 0;            // 没有特殊标志
    beginInfo.pInheritanceInfo = nullptr;  // 不继承（主命令缓冲）

    VkResult result = vkBeginCommandBuffer(
        m_commandBuffers[imageIndex], &beginInfo
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to begin recording command buffer");
    }

    // 02: 开始 RenderPass
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_renderPass;
    renderPassInfo.framebuffer = m_swapChainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = m_swapChainExtent;

    // 清屏颜色
    VkClearValue clearColor = {{{0.02f, 0.02f, 0.1f, 1.0f}}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(
        m_commandBuffers[imageIndex], 
        &renderPassInfo, 
        VK_SUBPASS_CONTENTS_INLINE
    );

    // 03: 绘制命令（暂时跳过）
    vkCmdBindPipeline(
        m_commandBuffers[imageIndex],
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_graphicsPipeline
    );

    VkBuffer vertexBuffers[] = {m_vertexBuffer};
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(
        m_commandBuffers[imageIndex], 
        0, 1, vertexBuffers, offsets
    );

    vkCmdDraw(m_commandBuffers[imageIndex], 3, 1, 0, 0);

    // 04: 结束 RenderPass
    vkCmdEndRenderPass(m_commandBuffers[imageIndex]);

    // 05: 结束录制
    result = vkEndCommandBuffer(m_commandBuffers[imageIndex]);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to record command buffer");
    }
}

// sync impl
void VkApp::createSyncObjects() {
    // 01: 调整数组大小
    m_imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    m_inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
    m_renderFinishedSemaphores.resize(m_swapChainImages.size()); // 紧跟交换链图片数量

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    // 02: 初始化与逻辑帧（In-Flight）相关的同步对象（大小为 2）
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_imageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateFence(m_device, &fenceInfo, nullptr, &m_inFlightFences[i]) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create synchronization objects for a frame");
        }
    }

    // 03: 单独初始化与交换链画布相关的信号量
    for (size_t i = 0; i < m_swapChainImages.size(); i++) {
        if (vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_renderFinishedSemaphores[i]) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create render finished semaphore for a swapchain image");
        }
    }

    std::cout << "Sync objects created successfully (" 
              << MAX_FRAMES_IN_FLIGHT << " fences, "
              << m_swapChainImages.size() << " render finished semaphores)" 
              << std::endl;
}

void VkApp::drawFrame() {
    // 步骤 1：等待当前帧的 Fence
    // 为什么需要等待？
    // 因为我们要确保上一轮使用这个帧索引的渲染已经完成
    // 这样我们才能安全地修改 CommandBuffer 和 Uniform Buffer
    // 我们在用帧之前，要确保这个帧没有别人用，这就是同步
    vkWaitForFences(
        m_device, 
        1,                                          // fence 数量
        &m_inFlightFences[m_currentFrame],           // fence 数组
        VK_TRUE,                                    // 等待所有（只有一个，所以无所谓）
        UINT64_MAX                                  // 超时时间（无限等待）
    );

    // 步骤 2：获取交换链图像
    // 从交换链中获取一个可用的图像索引
    // 这个函数会阻塞，直到有一个图像可用
    // 或者通过 Semaphore 来通知（我们使用 Semaphore）
    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(
        m_device,
        m_swapChain,
        UINT64_MAX,                                         // 超时时间
        m_imageAvailableSemaphores[m_currentFrame],          // 图像可用时信号这个 Semaphore
        VK_NULL_HANDLE,                                     // Fence（我们不用，用 Semaphore）
        &imageIndex                                         // 输出：可用的图像索引
    );

    // 检查交换链是否失效（比如窗口大小改变）
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        // 交换链需要重建（Part 10 实现）
        // 目前先跳过这一帧
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        throw std::runtime_error("Failed to acquire swap chain image");
    }

    // 步骤 3：重置 Fence
    // 为什么需要重置？
    // 因为 Fence 在上一帧被信号了（signaled）
    // 现在我们要重新使用它，必须重置为 unsignaled 状态
    vkResetFences(m_device, 1, &m_inFlightFences[m_currentFrame]);

    // 步骤 4：重置并录制 CommandBuffer
    // 重置 CommandBuffer，清空之前录制的命令
    vkResetCommandBuffer(m_commandBuffers[imageIndex], 0);
    
    // 重新录制命令
    recordCommandBuffer(imageIndex);

    // 步骤 5：提交 CommandBuffer
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    // 等待的信号量：图像可用信号量
    // 也就是说，GPU 会等待图像可用后，才开始执行我们的命令
    VkSemaphore waitSemaphores[] = {
        m_imageAvailableSemaphores[m_currentFrame]
    };
    
    // 等待的阶段：在管线的哪个阶段等待？
    // COLOR_ATTACHMENT_OUTPUT_BIT = 颜色附着输出阶段
    // 为什么？因为我们要写入颜色附着，必须等图像可用
    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    
    // 要提交的 CommandBuffer
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &m_commandBuffers[imageIndex];
    
    // 信号量：渲染完成后信号
    // 这样呈现操作就知道可以开始显示了
    VkSemaphore signalSemaphores[] = {
        m_renderFinishedSemaphores[imageIndex]
    };
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    // 提交到图形队列
    // 最后一个参数是 Fence：当 GPU 完成这些命令后，信号这个 Fence
    result = vkQueueSubmit(
        m_graphicsQueue, 
        1, 
        &submitInfo, 
        m_inFlightFences[m_currentFrame]
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to submit draw command buffer");
    }

    // 步骤 6：呈现
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    
    // 等待的信号量：渲染完成信号量
    // 也就是说，呈现操作会等待渲染完成后才开始
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;
    
    // 要呈现的交换链
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_swapChain;
    
    // 要呈现的图像索引
    presentInfo.pImageIndices = &imageIndex;

    result = vkQueuePresentKHR(m_presentQueue, &presentInfo);

    // 检查呈现结果
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        // 交换链需要重建（Part 10 实现）
        // 目前先跳过
    }

    // 步骤 7：更新帧索引
    // 在 0 和 1 之间交替
    m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

// shaders impl
std::vector<char> VkApp::readFile(const std::string& filename) {
    // 以二进制模式打开文件，从末尾开始读取
    std::ifstream file(filename, std::ios::ate | std::ios::binary);

    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + filename);
    }

    // 获取文件大小
    size_t fileSize = (size_t)file.tellg();
    std::vector<char> buffer(fileSize);

    // 回到文件开头并读取
    file.seekg(0);
    file.read(buffer.data(), fileSize);

    file.close();
    return buffer;
}

// create shader module
VkShaderModule VkApp::createShaderModule(const std::vector<char>& code) {
    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule;
    VkResult result = vkCreateShaderModule(
        m_device, &createInfo, nullptr, &shaderModule
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create shader module");
    }

    return shaderModule;
}

// pipeline impl

void VkApp::createPipelineLayout() {
    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 0;
    pipelineLayoutInfo.pSetLayouts = nullptr;
    pipelineLayoutInfo.pushConstantRangeCount = 0;
    pipelineLayoutInfo.pPushConstantRanges = nullptr;

    VkResult result = vkCreatePipelineLayout(
        m_device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create pipeline layout");
    }

    std::cout << "Pipeline layout created successfully" << std::endl;
}

void VkApp::createGraphicsPipeline() {
    // 读取着色器
    auto vertShaderCode = readFile("shaders/shader.vert.spv");
    auto fragShaderCode = readFile("shaders/shader.frag.spv");

    // 创建着色器模块
    VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
    VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);

    // 着色器阶段
    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = {
        vertShaderStageInfo, fragShaderStageInfo
    };

    auto bindingDescription = Vertex::getBindingDescription();
    auto attributeDescriptions = Vertex::getAttributeDescriptions();

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = 
        static_cast<uint32_t>(attributeDescriptions.size());
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

    // 输入装配
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    // 视口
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

    // 光栅化
    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;

    // 多重采样
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // 深度模板
    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    // 颜色混合
    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = 
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    // 管线创建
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
    pipelineInfo.pDynamicState = nullptr;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = m_renderPass;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
    pipelineInfo.basePipelineIndex = -1;

    VkResult result = vkCreateGraphicsPipelines(
        m_device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_graphicsPipeline
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create graphics pipeline");
    }

    // 清理着色器模块
    vkDestroyShaderModule(m_device, fragShaderModule, nullptr);
    vkDestroyShaderModule(m_device, vertShaderModule, nullptr);

    std::cout << "Graphics pipeline created successfully" << std::endl;
}

// vertex struct impl
VkVertexInputBindingDescription Vertex::getBindingDescription() {
    VkVertexInputBindingDescription bindingDescription{};
    bindingDescription.binding = 0;
    bindingDescription.stride = sizeof(Vertex);
    bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return bindingDescription;
}

std::array<VkVertexInputAttributeDescription, 2> Vertex::getAttributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};

    attributeDescriptions[0].binding = 0;
    attributeDescriptions[0].location = 0;
    attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
    attributeDescriptions[0].offset = offsetof(Vertex, position);

    attributeDescriptions[1].binding = 0;
    attributeDescriptions[1].location = 1;
    attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributeDescriptions[1].offset = offsetof(Vertex, color);

    return attributeDescriptions;
}

// vertex buffer impl
uint32_t VkApp::findMemoryType(
    uint32_t typeFilter, 
    VkMemoryPropertyFlags properties) {
    
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &memProperties);

    std::cout<<"[findMemoryType]: memoryTypes are\n";
    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        std::cout<<"    "<<memProperties.memoryTypes[i].propertyFlags<<" \n";
        if ((typeFilter & (1 << i)) && 
            (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }

    throw std::runtime_error("Failed to find suitable memory type");
}

void VkApp::createBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VkMemoryPropertyFlags properties,
    VkBuffer& buffer,
    VkDeviceMemory& bufferMemory) {
    
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = vkCreateBuffer(m_device, &bufferInfo, nullptr, &buffer);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create buffer");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_device, buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        memRequirements.memoryTypeBits, properties
    );

    result = vkAllocateMemory(m_device, &allocInfo, nullptr, &bufferMemory);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to allocate buffer memory");
    }

    vkBindBufferMemory(m_device, buffer, bufferMemory, 0);
}

void VkApp::copyBuffer(
    VkBuffer srcBuffer, 
    VkBuffer dstBuffer, 
    VkDeviceSize size) {
    
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(m_device, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = 0;
    copyRegion.dstOffset = 0;
    copyRegion.size = size;
    vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_graphicsQueue);

    vkFreeCommandBuffers(m_device, m_commandPool, 1, &commandBuffer);
}

void VkApp::createVertexBuffer() {
    VkDeviceSize bufferSize = sizeof(m_vertices[0]) * m_vertices.size();

    // Staging Buffer
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(
        bufferSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer,
        stagingBufferMemory
    );

    void* data;
    vkMapMemory(m_device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, m_vertices.data(), (size_t)bufferSize);
    vkUnmapMemory(m_device, stagingBufferMemory);

    // Vertex Buffer
    createBuffer(
        bufferSize,
        VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        m_vertexBuffer,
        m_vertexBufferMemory
    );

    copyBuffer(stagingBuffer, m_vertexBuffer, bufferSize);

    vkDestroyBuffer(m_device, stagingBuffer, nullptr);
    vkFreeMemory(m_device, stagingBufferMemory, nullptr);

    std::cout << "Vertex buffer created successfully" << std::endl;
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
    createSwapChain();
    createImageViews();
    createRenderPass();
    createPipelineLayout();
    createGraphicsPipeline();
    createFramebuffers();
    createCommandPool();
    createVertexBuffer();
    createCommandBuffers();
    createSyncObjects();
    std::cout << "Vulkan initialization complete!" << std::endl;
}

void VkApp::cleanup() {
    vkDeviceWaitIdle(m_device);
    // 清理 Framebuffer
    for (auto framebuffer : m_swapChainFramebuffers) {
        vkDestroyFramebuffer(m_device, framebuffer, nullptr);
    }
    if (m_commandPool != VK_NULL_HANDLE) {
        vkFreeCommandBuffers(
            m_device, m_commandPool, 
            static_cast<uint32_t>(m_commandBuffers.size()), 
            m_commandBuffers.data()
        );
        vkDestroyCommandPool(m_device, m_commandPool, nullptr);
    }
    // 1. 清理和逻辑帧相关的信号量
    for (auto semaphore : m_imageAvailableSemaphores) {
        if (semaphore != VK_NULL_HANDLE) vkDestroySemaphore(m_device, semaphore, nullptr);
    }
    m_imageAvailableSemaphores.clear();

    // 2. 清理和画布插槽相关的信号量
    for (auto semaphore : m_renderFinishedSemaphores) {
        if (semaphore != VK_NULL_HANDLE) vkDestroySemaphore(m_device, semaphore, nullptr);
    }
    m_renderFinishedSemaphores.clear();

    // 3. 清理 Fence
    for (auto fence : m_inFlightFences) {
        if (fence != VK_NULL_HANDLE) vkDestroyFence(m_device, fence, nullptr);
    }
    m_inFlightFences.clear();

    // vertex buffer 删除
    vkDestroyBuffer(m_device, m_vertexBuffer, nullptr);
    vkFreeMemory(m_device, m_vertexBufferMemory, nullptr);

    // 清理管线
    vkDestroyPipeline(m_device, m_graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(m_device, m_pipelineLayout, nullptr);

    // 清理 imageView
    for (auto imageView : m_swapChainImageViews) {
        vkDestroyImageView(m_device, imageView, nullptr);
    }
    // 清理 RenderPass
    if (m_renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(m_device, m_renderPass, nullptr);
    }
    // 清理 Swapchain
    if (m_swapChain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(m_device, m_swapChain, nullptr);
    }
    // 清理 Device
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
    drawFrame();
}