#version 450

// 顶点输入（位置）
layout(location = 0) in vec2 inPosition;

void main() {
    // 直接传递位置（后续 Part 会添加变换矩阵）
    gl_Position = vec4(inPosition, 0.0, 1.0);
}