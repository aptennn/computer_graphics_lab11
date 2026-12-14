#include "shader_program.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
// FbGod, created: 14.12.2026
// Лекция 16, слайд 7. Одинаково компилируем оба шейдера, тип задаём через type.
GLuint compileShader(GLenum type, const std::filesystem::path& path) {
    // Сначала читаем весь текст GLSL из файла.
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open shader: " + path.string());
    }
    std::ostringstream stream;
    stream << input.rdbuf();
    const std::string source = stream.str();
    const char* text = source.c_str();

    // Создаём шейдер, передаём одну строку с исходным кодом и запускаем компиляцию.
    const GLuint shader = glCreateShader(type);
    if (shader == 0) {
        throw std::runtime_error("Cannot create shader: " + path.string());
    }
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    // glCompileShader не возвращает результат. Запрашиваем его у самого шейдера.
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        // Узнаём длину сообщения драйвера, затем читаем его целиком.
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(static_cast<std::size_t>(length) + 1);
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed: " + path.string() + "\n" + log.data());
    }
    return shader;
}
}

// FbGod, created: 14.12.2026
// Лекция 14, слайды 36–38. Собираем пару шейдеров в одну программу.
ShaderProgram::ShaderProgram(const std::filesystem::path& vertexPath,
                             const std::filesystem::path& fragmentPath) {
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexPath);
    GLuint fragment = 0;
    try {
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentPath);
        program_ = glCreateProgram();
        if (program_ == 0) {
            throw std::runtime_error("Cannot create shader program");
        }
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);

        // На Mac в GLSL 1.20 нет layout(location). Задаём те же номера, что в draw().
        glBindAttribLocation(program_, 0, "coord");
        glBindAttribLocation(program_, 1, "vertexColor");
        glLinkProgram(program_);

        // Оба шейдера могут скомпилироваться, но не подойти друг другу.
        // Например, один передаёт цвет vec4, а второй ждёт vec3. Проверяем всю программу.
        GLint success = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &success);
        if (success != GL_TRUE) {
            GLint length = 0;
            glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
            std::vector<char> log(static_cast<std::size_t>(length) + 1);
            glGetProgramInfoLog(program_, length, nullptr, log.data());
            throw std::runtime_error("Shader link error: " + vertexPath.string() + " + " +
                                     fragmentPath.string() + "\n" + log.data());
        }
    } catch (...) {
        // Удаляем то, что успели создать. Саму ошибку передаём в main для вывода в консоль.
        glDeleteShader(vertex);
        if (fragment != 0) glDeleteShader(fragment);
        if (program_ != 0) glDeleteProgram(program_);
        throw;
    }
    // После успешной линковки для рисования достаточно программы.
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

// FbGod, created: 14.12.2026
// В конце работы освобождаем саму программу, пока ещё есть контекст OpenGL.
ShaderProgram::~ShaderProgram() {
    glDeleteProgram(program_);
}

// FbGod, created: 14.12.2026
// Выбираем программу перед передачей uniform и рисованием фигуры.
void ShaderProgram::use() const {
    glUseProgram(program_);
}
