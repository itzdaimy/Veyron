#include "symbols.hpp"
#include "icons/shapes.hpp"

namespace veyron::ui {

void row_icon(const Drawing& d, Icon icon, float x, float y, Color color) noexcept
{
    if (const auto shape = shapes::row(icon); !shape.empty())
        d.icon(shape, x, y, 24, color);
}

void chevron(const Drawing& d, float x, float y, int side, Color color) noexcept
{
    if (d.icon(side > 0 ? shapes::chevron_right : shapes::chevron_left, x, y, 24, color))
        return;
    const auto offset = 2.8f * side;
    d.path({{x - offset, y - 6}, {x + offset, y}, {x - offset, y + 6}}, color, 2.2f);
}

void switch_mark(const Drawing& d, float x, float y, bool on, bool selected) noexcept
{
    const auto base = selected ? ink : white;
    if (on) {
        d.rect(x - 17, y - 9, 34, 18, pink);
        d.rect(x + 2, y - 6, 12, 12, white);
        return;
    }
    d.rect(x - 17, y - 9, 34, 18, base.alpha(0.15f));
    d.frame(x - 17, y - 9, 34, 18, base.alpha(0.38f));
    d.rect(x - 14, y - 6, 12, 12, base.alpha(0.8f));
}

static void disc(const Drawing& d, float x, float y, float size, Color color) noexcept
{
    if (!d.icon(shapes::disc, x, y, size, color))
        d.circle(x, y, size / 2, color);
}

static bool playstation_mark(const Drawing& d, Button button, float x, float y) noexcept
{
    switch (button) {
    case Button::select: return d.icon(shapes::cross, x, y, 26, ink);
    case Button::back: return d.icon(shapes::circle, x, y, 26, ink);
    default: return d.icon(shapes::square, x, y, 26, ink);
    }
}

static std::string_view button_letter(Prompts device, Button button) noexcept
{
    if (device == Prompts::playstation)
        return button == Button::select ? "X" : button == Button::back ? "O" : "[]";
    if (button == Button::pin)
        return device == Prompts::xbox ? "X" : "Y";
    return (device == Prompts::xbox) == (button == Button::select) ? "A" : "B";
}

void face_button(const Drawing& d, Prompts device, Button button, float x, float y) noexcept
{
    disc(d, x, y, 24, {0.06f, 0.05f, 0.1f});
    disc(d, x, y, 21, white);
    if (device != Prompts::playstation || !playstation_mark(d, button, x, y))
        d.text(button_letter(device, button), x, y, 15, ink, VISE_TEXT_ALIGN_CENTER, Face::strong);
}

void pin_mark(const Drawing& d, float x, float y) noexcept
{
    d.icon(shapes::pinned, x, y, 20, pink);
}

void keycap(const Drawing& d, std::string_view key, float x, float y, float w) noexcept
{
    d.rect(x - w / 2, y - 11, w, 22, white);
    d.text(key, x, y, 13, ink, VISE_TEXT_ALIGN_CENTER, Face::strong);
}

}
