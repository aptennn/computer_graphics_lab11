#version 330 compatibility

layout(location = 0) in vec2 coord;
layout(location = 1) in vec4 vertexColor;
out vec4 interpolatedColor;

void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
    interpolatedColor = vertexColor;
}
