#version 330 compatibility

// Егор: закрашивает фигуру постоянным цветом.

out vec4 fragmentColor;

void main() {
    // Задание 2: цвет задан константой непосредственно в шейдере.
    fragmentColor = vec4(0.9, 0.25, 0.15, 1.0);
}
