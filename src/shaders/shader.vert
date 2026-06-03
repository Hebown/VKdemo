#version 450

// 顶点输入（位置）
layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec3 inColor;      // 从顶点缓冲区读取颜色

layout(location = 1) out vec3 outColor;    // 输出到片段着色器

void main() {
    gl_Position = vec4(inPosition, 0.0, 1.0);
    outColor = inColor;                    // 传递颜色
}