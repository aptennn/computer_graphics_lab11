#pragma once

#include <GL/glew.h>
#include <vector>

// Общий формат для всех трёх фигур. Цвет хранится отдельно для каждой вершины.
struct Vertex {
    GLfloat x, y;
    GLfloat r, g, b, a;
};

struct Figure {
    std::vector<Vertex> vertices;
    GLenum primitive;
};
