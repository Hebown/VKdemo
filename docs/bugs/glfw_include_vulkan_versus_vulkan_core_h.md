太棒了，你能通过更换头文件精准解决这个 Bug！这说明你踩中了 C++ 跨平台开发和 Vulkan/GLFW 混用时最经典、也最隐蔽的一个大坑：**独立编译单元下的“唯一定义原则”（ODR, One Definition Rule）违背，导致的内存布局（Memory Layout）不一致**。

让我们把时钟拨回编译器工作的时刻，看看换成 `<vulkan/vulkan.h>` 究竟在底层改变了什么。

---

## 核心原理：类的大小（Size）在不同的 `.cpp` 中缩水了

在 C++ 中，每一个 `.cpp` 文件都是一个**独立的编译单元**。编译器在编译 `main.cpp` 和 `vk_app.cpp` 时，是分别把它们翻译成 `.obj` 文件的，此时它们相互之间一无所知。

编译器计算一个类（比如 `VkApp`）在内存中占用多少字节，完全取决于它在**当前编译单元**中看到的成员变量。

### 1. 为什么 `<vulkan/vulkan_core.h>` 会导致大小不一致？

`vulkan_core.h` 是 Vulkan 的核心头文件，它包含了绝大多数平台无关的 API、结构体和句柄（比如 `VkInstance`, `VkDevice`）。**但是，它排除了所有与特定操作系统窗口系统（WSI）相关的定义。**

在 Windows 平台上，Vulkan 完整的头文件 `<vulkan/vulkan.h>` 内部大致是这样工作的：

```cpp
// vulkan.h 内部伪代码
#include "vulkan_core.h" // 先引入核心定义

#if defined(VK_USE_PLATFORM_WIN32_KHR)
    #include "vulkan_win32.h" // 只有定义了宏，才会引入 Windows 专属定义
#endif

```

当你的代码混合使用这两个头文件时，发生了极其艺术性的巧合：

#### 在 `vk_app.cpp` 的视角下：

你引入了 `vk_app.hpp`，而它之前只引入了 `<vulkan/vulkan_core.h>`。

* 此时，编译器**没有**全局的 Windows 平台宏（如 `VK_USE_PLATFORM_WIN32_KHR`）。
* 在核心头眼里，像 `VkSurfaceKHR` 这种涉及窗口系统的句柄，可能会被降级解析为最基础的通用指针类型（例如 `uint64_t` 或 `void*`）。

#### 在 `main.cpp` 的视角下：

你引入了 `window.hpp`，它里面写了：

```cpp
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

```

* 当 GLFW 看到 `GLFW_INCLUDE_VULKAN` 时，它非常聪明。它知道当前是在 Windows 平台环境，于是它在内部自动帮你 `#define VK_USE_PLATFORM_WIN32_KHR`，然后再去调用 `<vulkan/vulkan.h>`。
* 此时，Windows 专属的扩展和特定类型全被激活了。

---

## 灾难降临：内存对齐与越界改写

因为两个 `.cpp` 文件看到的 Vulkan 结构体甚至指针的底层定义有微弱的差异，导致：

* **`main.cpp` 认为：** `VkApp` 类的大小是 **$X$ 字节**，并在栈上为 `app` 变量开辟了 $X$ 字节的空间。
* **`vk_app.cpp` 认为：** `VkApp` 类的大小是 **$Y$ 字节**（由于缺少平台宏或对齐方式不同，导致 $Y > X$）。

当你在 `main.cpp` 中调用构造函数，进入 `vk_app.cpp` 的 `createLogicalDevice()` 时：

```cpp
// 在 vk_app.cpp 内部执行
vkGetDeviceQueue(m_device, ..., &m_graphicsQueue);
vkGetDeviceQueue(m_device, ..., &m_presentQueue);

```

`vk_app.cpp` 会根据它眼中的类布局（$Y$ 字节的结构），去寻找 `m_graphicsQueue` 和 `m_presentQueue` 在类内部的内存偏移量（Offset）。

因为 $Y > X$，`vk_app.cpp` 计算出来的写入地址，**已经超过了 `main.cpp` 在栈上实际为 `app` 分配的边界！**

1. `vkGetDeviceQueue` 忠实地向那个越界的地址写入了 8 字节的句柄指针。
2. 这个写入直接**践踏**了栈上紧邻 `app` 变量的其他局部变量，或者破坏了 MSVC 在 Debug 模式下专门用于检测越界的“金丝雀安全区域”（Guard Bytes/Canary）。
3. 当 `main` 函数执行完毕准备退出时，MSVC 检查发现这块安全区域被改写了，于是果断弹窗：`Stack around the variable 'app' was corrupted`。

---

## 为什么换成 `<vulkan/vulkan.h>` 就好了？

当你统一把头文件换成 `<vulkan/vulkan.h>`，或者通过 `window.hpp` 统一引入后：
无论是 `main.cpp` 还是 `vk_app.cpp`，它们在编译时都走的是相同的宏激活流程，看到了完全一模一样的 `VkInstance`、`VkSurfaceKHR` 和类成员布局。

此时：


$$\text{main.cpp 眼中的 Size } X == \text{vk\_app.cpp 眼中的 Size } Y$$

两个编译单元达成了完美的共识，内存偏移量完全对齐，越界写入自然就消失了。

> 💡 **避坑总结**：在 C++ 开发（尤其是图形学 Vulkan/OpenGL）中，**永远不要在不同的头文件里混用底层核心头文件（如 `vulkan_core.h`）和上层包装头文件（如 `vulkan.h` 或带有平台的 GLFW）**。保持全局头文件引入的高度一致，能帮你默默杀掉 90% 的诡异内存 Bug。