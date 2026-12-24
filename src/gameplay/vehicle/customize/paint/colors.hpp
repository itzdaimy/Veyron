#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct PaintColor {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    bool operator==(const PaintColor&) const = default;
};

struct NamedColor {
    std::string_view name;
    PaintColor color;
};

inline constexpr std::array<NamedColor, 20> named_colors = {{
    {"Black", {12, 12, 14}},
    {"Graphite", {48, 52, 58}},
    {"Gray", {110, 113, 118}},
    {"Silver", {165, 170, 178}},
    {"White", {240, 240, 240}},
    {"Red", {200, 20, 20}},
    {"Dark red", {95, 12, 18}},
    {"Orange", {245, 100, 15}},
    {"Gold", {190, 145, 55}},
    {"Yellow", {245, 205, 25}},
    {"Lime", {110, 225, 40}},
    {"Green", {25, 140, 60}},
    {"Dark green", {15, 70, 40}},
    {"Turquoise", {25, 205, 200}},
    {"Sky blue", {95, 170, 230}},
    {"Blue", {20, 75, 225}},
    {"Navy", {14, 28, 80}},
    {"Purple", {125, 35, 200}},
    {"Pink", {245, 55, 155}},
    {"Brown", {92, 56, 34}}
}};

enum class PaintLayer : std::uint8_t { primary, secondary, third };

inline constexpr std::array<std::string_view, 3> layer_names = {"Primary", "Secondary", "Third"};

constexpr int color_distance(PaintColor a, PaintColor b) noexcept
{
    const int red = a.red - b.red;
    const int green = a.green - b.green;
    const int blue = a.blue - b.blue;
    return red * red + green * green + blue * blue;
}

constexpr int find_color(PaintColor color) noexcept
{
    for (std::size_t i = 0; i < named_colors.size(); ++i) {
        if (named_colors[i].color == color)
            return static_cast<int>(i);
    }
    return -1;
}

constexpr int closest_color(PaintColor color) noexcept
{
    std::size_t best = 0;
    for (std::size_t i = 1; i < named_colors.size(); ++i) {
        if (color_distance(named_colors[i].color, color) < color_distance(named_colors[best].color, color))
            best = i;
    }
    return static_cast<int>(best);
}

}
