#include "shader_program.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
GLuint compileShader(GLenum type, const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open shader: " + path.string());
    }
    std::ostringstream stream;
    stream << input.rdbuf();
    const std::string source = stream.str();
    const char* text = source.c_str();
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length) + 1);
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(path.string() + ":\n" + log.data());
    }
    return shader;
}
}

ShaderProgram::ShaderProgram(const std::filesystem::path& vertexPath,
                             const std::filesystem::path& fragmentPath) {
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexPath);
    GLuint fragment = 0;
    try {
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentPath);
        program_ = glCreateProgram();
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        // GLSL 1.20 не поддерживает layout(location). Привязка задаётся до линковки.
        glBindAttribLocation(program_, 0, "coord");
        glBindAttribLocation(program_, 1, "vertexColor");
        glLinkProgram(program_);
        GLint success = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &success);
        if (success != GL_TRUE) {
            GLint length = 0;
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(length) + 1);
            glGetProgramInfoLog(program_, length, nullptr, log.data());
            throw std::runtime_error(std::string("Shader link error:\n") + log.data());
        }
    } catch (...) {
        glDeleteShader(vertex);
        if (fragment != 0) glDeleteShader(fragment);
        if (program_ != 0) glDeleteProgram(program_);
        throw;
    }
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

ShaderProgram::~ShaderProgram() {
    glDeleteProgram(program_);
}

void ShaderProgram::use() const {
    glUseProgram(program_);
}
