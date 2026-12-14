#version 120

// Егор: передаёт координаты вершины; вариант для Mac.

attribute vec2 coord;

void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
}
