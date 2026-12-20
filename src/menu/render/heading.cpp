#include "drawing.hpp"

namespace veyron::ui {

static float letter(const Drawing& d, char glyph) noexcept
{
    constexpr float weight = 2.8f;
    const auto stroke = [&](std::initializer_list<Point> points) { d.path(points, pink, weight); };
    const auto stem = [&](float x) { d.rect(x, 0, weight, 19, pink); };
    switch (glyph) {
    case 'H':
        stem(0);
        stem(7);
        d.rect(2, 8, 6, weight, pink);
        break;
    case 'M':
        stem(0);
        stem(10);
        stroke({{1.4f, 0.6f}, {6.4f, 12}, {11.4f, 0.6f}});
        return 15.5f;
    case 'E':
        stem(0);
        d.rect(1, 0, 7.5f, weight, pink);
        d.rect(1, 8, 6, weight, pink);
        d.rect(1, 16.2f, 7.5f, weight, pink);
        return 11;
    case 'S':
        d.arc(4.9f, 4.9f, 3.5f, 3.14f, 6.29f, pink, weight);
        stroke({{1.4f, 4.9f}, {1.4f, 6}, {8.4f, 13}, {8.4f, 14.1f}});
        d.arc(4.9f, 14.1f, 3.5f, 0, 3.15f, pink, weight);
        break;
    case 'T':
        d.rect(0, 0, 10, weight, pink);
        stem(3.6f);
        return 11.5f;
    case 'I':
        stem(0);
        return 5.6f;
    case 'N':
        stem(0);
        stem(7.7f);
        stroke({{1.4f, 0.7f}, {9.1f, 18.3f}});
        return 13.5f;
    case 'C':
    case 'O':
    case 'G':
        d.arc(5, 5, 3.6f, 3.14f, 6.29f, pink, weight);
        d.arc(5, 14, 3.6f, 0, 3.15f, pink, weight);
        d.rect(0, 4, weight, 11, pink);
        if (glyph == 'O')
            d.rect(7.2f, 4, weight, 11, pink);
        if (glyph == 'G') {
            d.rect(7.2f, 9, weight, 6, pink);
            d.rect(5, 9, 5, weight, pink);
        }
        break;
    case 'R':
        stem(0);
        d.rect(1, 0, 4, weight, pink);
        d.rect(1, 8, 4, weight, pink);
        d.arc(5, 5.4f, 4, -1.57f, 1.57f, pink, weight);
        stroke({{5, 9}, {9, 18.5f}});
        break;
    case 'L':
        stem(0);
        d.rect(1, 16.2f, 7.5f, weight, pink);
        return 10;
    }
    return 12.5f;
}

void heading(Drawing d, std::string_view title) noexcept
{
    d.x += 18 * d.scale;
    d.y += 102 * d.scale;
    for (const char glyph : title)
        d.x += letter(d, glyph) * d.scale;
}

}
