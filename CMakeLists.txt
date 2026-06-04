cmake_minimum_required(VERSION 3.20)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(VCPKG_ROOT "d:\\vcpkg")
set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}\\scripts\\buildsystems\\vcpkg.cmake")
project(GraphicsPractice VERSION 1.0.0 LANGUAGES CXX)
string(REPLACE "/showIncludes" "" CMAKE_DEPFILE_FLAGS_C "${CMAKE_DEPFILE_FLAGS_C}")
string(REPLACE "/showIncludes" "" CMAKE_DEPFILE_FLAGS_CXX "${CMAKE_DEPFILE_FLAGS_CXX}")

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

set(CPP_SRC_ROOT "src/cpp")
set(VK_ENGINE_ROOT "${CPP_SRC_ROOT}/VulkanEngine")

add_executable(${PROJECT_NAME}
    ${CPP_SRC_ROOT}/main.cpp
    ${CPP_SRC_ROOT}/window.cpp
    # VulkanEngine 模块（按依赖顺序排列）
    ${VK_ENGINE_ROOT}/Common.cpp
    ${VK_ENGINE_ROOT}/Instance.cpp
    ${VK_ENGINE_ROOT}/PhysicalDevice.cpp
    ${VK_ENGINE_ROOT}/LogicalDevice.cpp
    ${VK_ENGINE_ROOT}/SwapChain.cpp
    ${VK_ENGINE_ROOT}/RenderPass.cpp
    ${VK_ENGINE_ROOT}/PipelineBuilder.cpp
    ${VK_ENGINE_ROOT}/Framebuffer.cpp
    ${VK_ENGINE_ROOT}/Command.cpp
    ${VK_ENGINE_ROOT}/Buffer.cpp
    ${VK_ENGINE_ROOT}/Sync.cpp
    ${VK_ENGINE_ROOT}/VkEngine.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/${CPP_SRC_ROOT}
)

# 假设着色器源文件位于 ${CMAKE_CURRENT_SOURCE_DIR}/shaders 下，编译为 .spv 后放入 bin/shaders
set(SHADER_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders)
set(SHADER_DST_DIR ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders)

# 创建目标目录
file(MAKE_DIRECTORY ${SHADER_DST_DIR})

# 收集所有需要编译的着色器文件
file(GLOB_RECURSE SHADER_FILES CONFIGURE_DEPENDS
    "${SHADER_SRC_DIR}/*.vert"
    "${SHADER_SRC_DIR}/*.frag"
)

# 为每个着色器添加编译命令
foreach(SHADER_FILE ${SHADER_FILES})
    get_filename_component(SHADER_NAME ${SHADER_FILE} NAME)
    get_filename_component(SHADER_EXT ${SHADER_FILE} EXT)
    set(OUTPUT_FILE ${SHADER_DST_DIR}/${SHADER_NAME}.spv)
    add_custom_command(
        TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_DST_DIR}
        COMMAND glslc -c ${SHADER_FILE} -o ${OUTPUT_FILE}
        BYPRODUCTS ${OUTPUT_FILE}
        COMMENT "Compiling ${SHADER_NAME} to SPIR-V"
    )
endforeach()
