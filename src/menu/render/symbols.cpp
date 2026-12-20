#include "symbols.hpp"

namespace veyron::ui {

void chevron(const Drawing& d, float x, float y, int side, Color color) noexcept
{
    const auto offset = 2.8f * side;
    d.path({{x - offset, y - 6}, {x + offset, y}, {x - offset, y + 6}}, color, 2.2f);
}

static void sliders(const Drawing& d, Color c) noexcept
{
    for (int i = 0; i < 3; ++i) {
        const float x = 7.f * (i - 1);
        const float y = i == 1 ? 4.f : -3.f;
        d.line(x, -10, x, y - 3, c, 1.8f);
        d.arc(x, y, 2.6f, 0, 6.29f, c, 1.6f);
        d.line(x, y + 3, x, 10, c, 1.8f);
    }
}

void row_icon(const Drawing& draw, Page page, int row, float x, float y, Color c) noexcept
{
    auto d = draw;
    d.x += x * d.scale;
    d.y += y * d.scale;
    if (page == Page::home) {
        if (row == 0) {
            sliders(d, c);
        } else if (row == 1) {
            d.path({{-3, 5}, {-8, 9}, {-11, 8}, {-12, 5}, {-10, -5}, {-7, -8}, {-4, -8},
                    {-2, -7}, {2, -7}, {4, -8}, {7, -8}, {10, -5}, {12, 5}, {11, 8}, {8, 9},
                    {3, 5}, {-3, 5}}, c, 1.8f);
            d.line(-8, -1, -2, -1, c, 1.7f);
            d.line(-5, -4, -5, 2, c, 1.7f);
            d.circle(4, 0, 1.35f, c);
            d.circle(7, -3, 1.35f, c);
        } else {
            d.path({{2, -5}, {2, -9}, {-9, -9}, {-9, 9}, {2, 9}, {2, 5}}, c);
            d.line(-3, 0, 11, 0, c);
            chevron(d, 8, 0, 1, c);
        }
    } else if (row == 0) {
        d.path({{-9, -2}, {-9, -9}, {-2, -9}}, c);
        d.path({{9, -2}, {9, -9}, {2, -9}}, c);
        d.path({{-9, 2}, {-9, 9}, {-2, 9}}, c);
        d.path({{9, 2}, {9, 9}, {2, 9}}, c);
        d.rect(-4, -3, 8, 6, c);
    } else if (row == 1) {
        d.arc(0, 0, 9, 0, 6.29f, c);
        for (int i = -8; i <= 8; ++i)
            d.line(0, static_cast<float>(i), std::sqrt(81.f - i * i), static_cast<float>(i), c, 1.3f);
    } else {
        d.arc(0, 0, 8.5f, -2.65f, 2.85f, c);
        d.path({{-8, -10}, {-8, -3}, {-1, -3}}, c);
    }
}

void face_button(const Drawing& d, Prompts device, bool select, float x, float y) noexcept
{
    d.circle(x, y, 12, {0.06f, 0.05f, 0.1f});
    d.circle(x, y, 10.5f, white);
    if (device == Prompts::playstation) {
        if (select) {
            d.line(x - 5, y - 5, x + 5, y + 5, ink, 2.8f);
            d.line(x - 5, y + 5, x + 5, y - 5, ink, 2.8f);
        } else {
            d.arc(x, y, 6, 0, 6.29f, ink, 2.5f);
        }
    } else {
        const bool a = (device == Prompts::xbox) == select;
        d.text(a ? "A" : "B", x, y - 0.5f, 17, ink, VISE_TEXT_ALIGN_CENTER, VISE_TEXT_WEIGHT_BOLD);
    }
}

void keycap(const Drawing& d, std::string_view key, float x, float y, float w) noexcept
{
    d.rect(x - w / 2, y - 11, w, 22, white, 3);
    d.text(key, x, y - 0.75f, 14, ink, VISE_TEXT_ALIGN_CENTER, VISE_TEXT_WEIGHT_BOLD);
}

}
