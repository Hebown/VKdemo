#version 450

// 输出颜色
layout(location = 0) out vec4 outColor;
layout(location = 1) in vec3 inColor;
void main() {
    // 输出绿色（后续 Part 会添加颜色输入）
    outColor = vec4(inColor, 1.0);
}