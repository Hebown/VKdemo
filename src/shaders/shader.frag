#version 450

// 输出颜色
layout(location = 0) out vec4 outColor;
layout(location = 1) in vec4 inColor;
void main() {
    outColor = vec4(inColor);
}