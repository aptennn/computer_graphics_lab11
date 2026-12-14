#version 330 compatibility

in vec4 interpolatedColor;
out vec4 fragmentColor;

void main() {
    // Задание 4: цвет автоматически интерполируется между вершинами.
    fragmentColor = interpolatedColor;
}
