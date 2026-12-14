#version 120

attribute vec2 coord;
attribute vec4 vertexColor;
varying vec4 interpolatedColor;

void main() {
    gl_Position = vec4(coord, 0.0, 1.0);
    interpolatedColor = vertexColor;
}
