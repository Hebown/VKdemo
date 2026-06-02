#version 450

// 输出颜色
layout(location = 0) out vec4 outColor;

void main() {
    // 输出绿色（后续 Part 会添加颜色输入）
    outColor = vec4(0.0, 0.8, 0.2, 1.0);
}