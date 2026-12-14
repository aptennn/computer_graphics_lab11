#version 330 compatibility

uniform vec4 fillColor;
out vec4 fragmentColor;

void main() {
    // Задание 3: общий цвет поступает из основной программы.
    fragmentColor = fillColor;
}
