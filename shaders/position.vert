#version 330 compatibility

// Егор: передаёт координаты вершины в gl_Position.

layout(location = 0) in vec2 coord;

void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
}
