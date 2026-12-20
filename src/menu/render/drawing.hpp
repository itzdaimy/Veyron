#pragma once

#include <vise.hpp>

#include <cmath>
#include <initializer_list>

namespace veyron::ui {

struct Color {
    float r, g, b, a = 1.f;
    Color alpha(float value) const noexcept { return {r, g, b, value}; }
};

inline constexpr Color white{0.985f, 0.975f, 0.985f};
inline constexpr Color pink{1.f, 0.49f, 0.67f};
inline constexpr Color ink{0.12f, 0.12f, 0.18f};
inline constexpr Color muted{0.85f, 0.83f, 0.87f};

struct Point { float x, y; };

struct Drawing {
    const vise_draw_api_v1& api;
    float x, y, scale;

    void rect(float left, float top, float w, float h, Color c, float radius = 0) const noexcept
    {
        api.draw_rect(api.ctx, x + left * scale, y + top * scale, w * scale, h * scale,
                      c.r, c.g, c.b, c.a, radius * scale);
    }

    void gradient(float left, float top, float w, float h, Color a, Color b, bool vertical = false) const noexcept
    {
        if (!api.draw_rect_gradient) {
            rect(left, top, w, h, a.alpha((a.a + b.a) / 2));
            return;
        }
        api.draw_rect_gradient(api.ctx, x + left * scale, y + top * scale, w * scale, h * scale,
                               a.r, a.g, a.b, a.a, b.r, b.g, b.b, b.a,
                               vertical ? VISE_GRADIENT_VERTICAL : VISE_GRADIENT_HORIZONTAL);
    }

    void line(float ax, float ay, float bx, float by, Color c, float width = 2) const noexcept
    {
        api.draw_line(api.ctx, x + ax * scale, y + ay * scale, x + bx * scale, y + by * scale,
                      c.r, c.g, c.b, c.a, width * scale);
    }

    void path(std::initializer_list<Point> points, Color c, float width = 2) const noexcept
    {
        if (points.size() < 2)
            return;
        Point previous = *points.begin();
        for (auto p = points.begin() + 1; p != points.end(); ++p) {
            line(previous.x, previous.y, p->x, p->y, c, width);
            if (p + 1 != points.end())
                circle(p->x, p->y, width / 2, c);
            previous = *p;
        }
    }

    void circle(float cx, float cy, float radius, Color c) const noexcept
    {
        rect(cx - radius, cy - radius, 2 * radius, 2 * radius, c, radius);
    }

    void arc(float cx, float cy, float radius, float from, float to, Color c, float weight = 2,
             int pieces = 0) const noexcept
    {
        const int segments = pieces ? pieces : radius > 5 ? 20 : 10;
        const float step = (to - from) / segments;
        const float overlap = (0.25f * weight + 0.6f) / (radius * step);
        const float cosine = std::cos(step), sine = std::sin(step);
        float px = radius * std::cos(from);
        float py = radius * std::sin(from);
        for (int i = 0; i < segments; ++i) {
            const float nx = px * cosine - py * sine;
            const float ny = py * cosine + px * sine;
            const float dx = (nx - px) * overlap;
            const float dy = (ny - py) * overlap;
            line(cx + px - dx, cy + py - dy, cx + nx + dx, cy + ny + dy, c, weight);
            px = nx;
            py = ny;
        }
    }

    void text(std::string_view label, float left, float center_y, float size, Color c,
              int align = VISE_TEXT_ALIGN_LEFT, int weight = VISE_TEXT_WEIGHT_SEMIBOLD) const noexcept
    {
        api.draw_text_px(api.ctx, x + left * scale, y + (center_y - size / 2) * scale,
                         vise::view(label), size * scale, weight, c.r, c.g, c.b, c.a, align);
    }
};

inline constexpr float width = 384;
inline constexpr float header_height = 88;
inline constexpr float list_top = 136;
inline constexpr float row_height = 48;

void heading(Drawing draw, std::string_view title) noexcept;

}
