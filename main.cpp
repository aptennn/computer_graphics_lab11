#include <GL/glew.h> // GLEW должен подключаться раньше заголовков OpenGL/SFML.
#include <SFML/Window.hpp>

#include "fan.h"
#include "quadrilateral.h"
#include "pentagon.h"
#include "shader_program.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <optional>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
enum class FillMode { Constant, Uniform, Gradient };

//Лилия
enum class Shape { Quadrilateral, Fan, Pentagon };

const char *shapeTitle(Shape shape)
{
    switch (shape) {
    case Shape::Quadrilateral: return "Quadrilateral";
    case Shape::Fan:           return "Fan";
    case Shape::Pentagon:      return "Pentagon";
    }
    return "?";
}

constexpr std::array<const char*, 3> modeNames = {
    "constant shader color", "uniform color", "vertex color gradient"
};

//Лилия
Figure makeShape(Shape shape)
{
    switch (shape) {
    case Shape::Quadrilateral: return makeQuadrilateral();
    case Shape::Fan:           return makeFan();
    case Shape::Pentagon:      return makePentagon();
    }
    return makeQuadrilateral();
}

std::filesystem::path shaderDirectory(const char* executable) {
#ifdef _WIN32
    (void)executable;
    std::wstring path(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length == path.size()) {
        throw std::runtime_error("Cannot locate executable directory");
    }
    path.resize(length);
    return std::filesystem::path(path).parent_path() / "shaders";
#else
    return std::filesystem::absolute(executable).parent_path() / "shaders";
#endif
}

// Егор: загрузка вершин в VBO и отрисовка фигуры без VAO.
class FigureBuffer {
public:
    explicit FigureBuffer(const Figure& figure)
        : primitive_(figure.primitive), count_(static_cast<GLsizei>(figure.vertices.size())) {
        glGenBuffers(1, &vbo_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(figure.vertices.size() * sizeof(Vertex)),
                     figure.vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    ~FigureBuffer() { glDeleteBuffers(1, &vbo_); }
    FigureBuffer(const FigureBuffer&) = delete;
    FigureBuffer& operator=(const FigureBuffer&) = delete;

    void draw(FillMode mode) const {
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<const void*>(offsetof(Vertex, x)));
        if (mode == FillMode::Gradient) {
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<const void*>(offsetof(Vertex, r)));
        }

        // FbGod, created: 14.12.2026
        // У веера здесь GL_TRIANGLE_FAN, 0 и 8. Передаём число вершин, а треугольников будет 6.
        glDrawArrays(primitive_, 0, count_);

        if (mode == FillMode::Gradient) glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

private:
    GLuint vbo_ = 0;
    GLenum primitive_;
    GLsizei count_;
};

void resizeViewport(sf::Vector2u size) {
    // Квадратная область сохраняет пропорции фигуры при изменении размера окна.
    const auto side = static_cast<GLsizei>(size.x < size.y ? size.x : size.y);
    glViewport((static_cast<GLsizei>(size.x) - side) / 2,
               (static_cast<GLsizei>(size.y) - side) / 2, side, side);
}

void checkOpenGL() {
    const GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        throw std::runtime_error("OpenGL error: " + std::to_string(error));
    }
}

using Pixel = std::array<unsigned char, 4>;

Pixel readPixel(int x, int y) {
    Pixel pixel{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    return pixel;
}

bool closeColor(const Pixel& pixel, const Pixel& expected) {
    for (std::size_t channel = 0; channel < 4; ++channel) {
        if (std::abs(static_cast<int>(pixel[channel]) - expected[channel]) > 2) return false;
    }
    return true;
}

// FbGod, created: 14.12.2026
void checkFrame(FillMode mode, sf::Vector2u size, Shape shape) {
    const int width = static_cast<int>(size.x);
    const int height = static_cast<int>(size.y);
    Pixel left, right;
    if (shape == Shape::Fan) {
        // Центры крайних треугольников лежат в точках (-0.54, -0.08) и (0.54, -0.08).
        // Переводим из диапазона [-1, 1] в доли окна: например, (-0.54 + 1) / 2 = 0.23.
        left = readPixel(width * 23 / 100, height * 46 / 100);
        right = readPixel(width * 77 / 100, height * 46 / 100);
    } else if (shape == Shape::Pentagon) {
        // Центры треугольников (0,4,5) и (0,1,2) веера.
        left  = readPixel(width * 30 / 100, height * 52 / 100);
        right = readPixel(width * 63 / 100, height * 28 / 100);
    } else {
        left = readPixel(width * 3 / 10, height * 3 / 10);
        right = readPixel(width * 7 / 10, height * 7 / 10);
    }
    if (mode == FillMode::Constant) {
        const Pixel expected{230, 64, 38, 255};
        if (!closeColor(left, expected) || !closeColor(right, expected)) {
            throw std::runtime_error("Constant-color framebuffer check failed");
        }
    } else if (mode == FillMode::Uniform) {
        const Pixel expected{38, 166, 230, 255};
        if (!closeColor(left, expected) || !closeColor(right, expected)) {
            throw std::runtime_error("Uniform-color framebuffer check failed");
        }
    } else if (shape == Shape::Fan) {
        // FbGod, created: 14.12.2026
        // В центре треугольника смешиваются поровну цвета трёх вершин.
        // Справа это белый, красный и оранжевый. Средний цвет RGB = (1, 0.5, 1/3).
        if (!closeColor(left, Pixel{128, 85, 255, 255}) ||
            !closeColor(right, Pixel{255, 128, 85, 255})) {
            throw std::runtime_error("Fan gradient check failed");
        }
    } else if (shape == Shape::Pentagon) {
        if (!closeColor(left,  Pixel{85, 204, 170, 255})
            || !closeColor(right, Pixel{255, 128, 85, 255})) {
            throw std::runtime_error("Pentagon gradient check failed");
    }
    } else {
        // Для выбранных цветов и геометрии проверяем именно интерполированные значения.
        const float span = 0.65f;
        const auto expectedAt = [=](int x, int y) -> Pixel {
            const float u = ((2.f * (static_cast<float>(x) + 0.5f) / width - 1.f) + span) / (2.f * span);
            const float v = ((2.f * (static_cast<float>(y) + 0.5f) / height - 1.f) + span) / (2.f * span);
            const float red = 1.f - u;
            const float green = u + v <= 1.f ? u + v : 2.f - u - v;
            const float blue = u + v <= 1.f ? 0.f : u + v - 1.f;
            return {static_cast<unsigned char>(std::lround(red * 255.f)),
                    static_cast<unsigned char>(std::lround(green * 255.f)),
                    static_cast<unsigned char>(std::lround(blue * 255.f)), 255};
        };
        if (!closeColor(left, expectedAt(width * 3 / 10, height * 3 / 10)) ||
            !closeColor(right, expectedAt(width * 7 / 10, height * 7 / 10))) {
            throw std::runtime_error("Interpolated-color framebuffer check failed");
        }
    }
    if (!closeColor(readPixel(5, 5), Pixel{20, 26, 36, 255})) {
        throw std::runtime_error("Background framebuffer check failed");
    }
    checkOpenGL();
    std::cout << "PASS: " << modeNames[static_cast<std::size_t>(mode)] << '\n';
}
}

// Егор: создание окна SFML и контекста OpenGL.
int main(int argc, char* argv[]) {
    try {
        // FbGod, created: 14.12.2026
        // С --fan показываем веер. К любой фигуре можно добавить --check для проверки цветов.
        //Лилия: +выбор между фигурами
        Shape shape = Shape::Quadrilateral;
        bool checkOnly = false;
        for (int i = 1; i < argc; ++i) {
             const std::string_view argument = argv[i];
             if (argument == "--fan") {
                shape = Shape::Fan;
            } else if (argument == "--pentagon") {
                shape = Shape::Pentagon;
            } else if (argument == "--check") {
                checkOnly = true;
            } else {
                std::cerr << "Usage: lab11_graphics [--fan|--pentagon] [--check]\n";
                return 1;
            }
}

        sf::ContextSettings settings;
#ifdef LAB11_LEGACY_GL
        settings.majorVersion = 2;
        settings.minorVersion = 1;
#else
        settings.majorVersion = 3;
        settings.minorVersion = 3;
#endif
        settings.attributeFlags = sf::ContextSettings::Default; // compatibility, без VAO
        // FbGod, created: 14.12.2026
        std::string title = std::string("Lab 11 - ") + shapeTitle(shape);
        sf::Window window(sf::VideoMode({600, 600}), title,
                          sf::Style::Default, sf::State::Windowed, settings);
        if (!window.setActive(true)) throw std::runtime_error("Cannot activate OpenGL context");

        const auto actual = window.getSettings();
        const unsigned int requiredVersion = settings.majorVersion * 10 + settings.minorVersion;
        if ((actual.attributeFlags & sf::ContextSettings::Core) != 0 ||
            actual.majorVersion * 10 + actual.minorVersion < requiredVersion) {
            throw std::runtime_error("Requested non-core OpenGL context is unavailable (no VAO)");
        }

        glewExperimental = GL_TRUE;
        const GLenum glewStatus = glewInit();
        if (glewStatus != GLEW_OK) {
            throw std::runtime_error(reinterpret_cast<const char*>(glewGetErrorString(glewStatus)));
        }
#ifdef LAB11_LEGACY_GL
        if (!GLEW_VERSION_2_1) throw std::runtime_error("OpenGL 2.1 is not available");
#else
        if (!GLEW_VERSION_3_3) throw std::runtime_error("OpenGL 3.3 is not available");
#endif
        checkOpenGL();
        std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n'
                  << "Renderer: " << glGetString(GL_RENDERER) << '\n'
                  << "1: constant | 2: uniform | 3: gradient | Esc: exit\n";

        auto shaderPath = shaderDirectory(argv[0]);
#ifdef LAB11_LEGACY_GL
        shaderPath /= "legacy";
#endif
        const ShaderProgram constant(shaderPath / "position.vert", shaderPath / "constant.frag");
        const ShaderProgram uniform(shaderPath / "position.vert", shaderPath / "uniform.frag");
        const ShaderProgram gradient(shaderPath / "gradient.vert", shaderPath / "gradient.frag");
        const std::array<const ShaderProgram*, 3> programs{&constant, &uniform, &gradient};
        const GLint fillColor = glGetUniformLocation(uniform.id(), "fillColor");
        if (fillColor == -1) throw std::runtime_error("Uniform fillColor not found");
        // FbGod, created: 14.12.2026
        // Один раз загружаем вершины выбранной фигуры. При смене заливки они остаются в VBO.
        std::optional<FigureBuffer> figure;
        figure.emplace(makeShape(shape));

        glClearColor(0.08f, 0.10f, 0.14f, 1.f);
        resizeViewport(window.getSize());
        window.setVerticalSyncEnabled(!checkOnly);

        // FbGod, created: 14.12.2026
        // 1 — цвет записан в constant.frag, 2 — передаём его из C++, 3 — берём цвета вершин.
        const auto drawFrame = [&](FillMode mode) {
            glClear(GL_COLOR_BUFFER_BIT);
            programs[static_cast<std::size_t>(mode)]->use();
            if (mode == FillMode::Uniform) {
                // glUniform вызывается после glUseProgram соответствующей программы.
                glUniform4f(fillColor, 0.15f, 0.65f, 0.9f, 1.f);
            }
            // В режиме градиента draw включает атрибут 1. OpenGL смешивает цвета внутри треугольника.
            figure->draw(mode);
            glUseProgram(0);
            checkOpenGL();
        };

        if (checkOnly) {
            for (const FillMode mode : {FillMode::Constant, FillMode::Uniform, FillMode::Gradient}) {
                drawFrame(mode);
                checkFrame(mode, window.getSize(), shape);
            }
            return 0;
        }

        FillMode mode = FillMode::Constant;
        bool running = true;
        window.setTitle(title + " | 1: constant | 2: uniform | 3: gradient");
        while (running) {
            while (const auto event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) running = false;
                if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                    resizeViewport(resized->size);
                }
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    switch (key->code) {
                    case sf::Keyboard::Key::Escape: running = false; break;
                    case sf::Keyboard::Key::Num1: mode = FillMode::Constant; break;
                    case sf::Keyboard::Key::Num2: mode = FillMode::Uniform; break;
                    case sf::Keyboard::Key::Num3: mode = FillMode::Gradient; break;
                    case sf::Keyboard::Key::Num4:
                        shape = Shape::Quadrilateral;
                        figure.emplace(makeShape(shape));
                        break;
                    case sf::Keyboard::Key::Num5:
                        shape = Shape::Fan;
                        figure.emplace(makeShape(shape));
                        break;
                    case sf::Keyboard::Key::Num6:
                        shape = Shape::Pentagon;
                        figure.emplace(makeShape(shape));
                        break;
                    default: break;
                    }
                    window.setTitle(std::string("Lab 11 - ") + shapeTitle(shape) + " | "
                                    + modeNames[static_cast<std::size_t>(mode)]
                                    + " | 1/2/3 mode, 4/5/6 shape");
                }
            }
            if (!running) break;
            drawFrame(mode);
            window.display();
        }
        // Сначала освобождаются VBO и программы, затем window закрывает контекст.
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
