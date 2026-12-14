#include "pentagon.h"

#include <array>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kRadius = 0.80f;
constexpr float kCenterY = -0.10f;

// Цвета внешних вершин (r, g, b, a). Центр — белый
constexpr std::array<std::array<float, 4>, 5> kColors = {{
    {1.0f, 0.0f, 0.0f, 1.0f}, // красный
    {1.0f, 0.5f, 0.0f, 1.0f}, // оранжевый
    {1.0f, 1.0f, 0.0f, 1.0f}, // жёлтый
    {0.0f, 1.0f, 0.0f, 1.0f}, // зелёный
    {0.0f, 0.4f, 1.0f, 1.0f}  // синий
}};
} // namespace

Figure makePentagon()
{
    Figure pentagon;
    pentagon.primitive = GL_TRIANGLE_FAN;

    pentagon.vertices.push_back({0.0f, kCenterY, 1.0f, 1.0f, 1.0f, 1.0f});

    for (int i = 0; i < 5; ++i) {
        const float angle = -kPi / 2.0f + static_cast<float>(i) * (2.0f * kPi / 5.0f);
        const auto &c = kColors[static_cast<std::size_t>(i)];
        pentagon.vertices.push_back({
            kRadius * std::cos(angle),
            kCenterY + kRadius * std::sin(angle),
            c[0], c[1], c[2], c[3]
        });
    }

    return pentagon;
}