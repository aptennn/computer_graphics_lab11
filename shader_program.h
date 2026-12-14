#pragma once

#include <GL/glew.h>
#include <filesystem>

// Вспомогательный минимум для запуска своей фигуры; подходит остальным участникам.
class ShaderProgram {
public:
    ShaderProgram(const std::filesystem::path& vertexPath,
                  const std::filesystem::path& fragmentPath);
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    GLuint id() const { return program_; }
    void use() const;

private:
    GLuint program_ = 0;
};
