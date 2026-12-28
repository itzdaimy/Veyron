#include "camera_bar.hpp"
#include "menu/render/drawing.hpp"

#include <algorithm>
#include <array>
#include <span>

namespace veyron {

using namespace ui;

namespace {

struct Hint {
    std::string_view label;
    std::array<std::string_view, 4> keys;
    bool lens = false;
};

constexpr std::array<Hint, 7> playstation_hints{{
    {"MOVE", {"Left stick"}}, {"LOOK", {"Right stick"}}, {"UP / DOWN", {"R2", "L2"}}, {"FAST", {"L3"}},
    {"ZOOM", {"R1", "L1"}, true}, {"TILT", {"D-pad"}, true}, {"STOP", {"Circle"}}
}};
constexpr std::array<Hint, 7> xbox_hints{{
    {"MOVE", {"Left stick"}}, {"LOOK", {"Right stick"}}, {"UP / DOWN", {"RT", "LT"}}, {"FAST", {"LS"}},
    {"ZOOM", {"RB", "LB"}, true}, {"TILT", {"D-pad"}, true}, {"STOP", {"B"}}
}};
constexpr std::array<Hint, 7> nintendo_hints{{
    {"MOVE", {"Left stick"}}, {"LOOK", {"Right stick"}}, {"UP / DOWN", {"ZR", "ZL"}}, {"FAST", {"LS"}},
    {"ZOOM", {"R", "L"}, true}, {"TILT", {"D-pad"}, true}, {"STOP", {"A"}}
}};

constexpr float bar_height = 58;
constexpr float label_size = 18;
constexpr float key_size = 15;
constexpr float key_gap = 6;
constexpr float hint_gap = 26;

std::array<Hint, 8> keyboard_hints(std::uint8_t menu_key) noexcept
{
    return {{
        {"MOVE", {"W", "A", "S", "D"}}, {"LOOK", {"Mouse"}}, {"UP / DOWN", {"Space", "Ctrl"}}, {"FAST", {"Shift"}},
        {"ZOOM", {"Z", "X"}, true}, {"TILT", {"Q", "E"}, true}, {"MENU", {menu_key_name(menu_key)}},
        {"STOP", {"Backspace"}}
    }};
}

std::span<const Hint> hints_for(Prompts device, std::span<const Hint> keyboard) noexcept
{
    switch (device) {
    case Prompts::playstation: return playstation_hints;
    case Prompts::xbox: return xbox_hints;
    case Prompts::nintendo: return nintendo_hints;
    default: return keyboard;
    }
}

float key_width(const Drawing& d, std::string_view key) noexcept
{
    return std::max(26.f, d.measure(key, key_size, Face::strong) + 16);
}

template <typename Use>
void each_key(const Hint& hint, Use&& use) noexcept
{
    for (const auto key : hint.keys) {
        if (!key.empty())
            use(key);
    }
}

float hint_width(const Drawing& d, const Hint& hint) noexcept
{
    float total = d.measure(hint.label, label_size, Face::display);
    each_key(hint, [&](std::string_view key) { total += key_gap + key_width(d, key); });
    return total;
}

}

void CameraBar::draw(const vise_draw_api_v1& api, const BarStyle& style, float strength) noexcept
{
    visible = true;
    const float scale = std::min(api.viewport_width / 1600.f, api.viewport_height / 900.f) * style.scale / 100.f;
    const auto keyboard = keyboard_hints(style.menu_key);
    const auto hints = hints_for(style.prompts, keyboard);
    Drawing d{api, 0, 0, scale, &type, true};
    const auto shown = [&](const Hint& hint) { return style.lens || !hint.lens; };
    float total = -hint_gap;
    for (const auto& hint : hints) {
        if (shown(hint))
            total += hint_width(d, hint) + hint_gap;
    }
    d.scale = std::min(scale, 0.96f * api.viewport_width / total);
    d.y = api.viewport_height - bar_height * d.scale;

    const float across = api.viewport_width / d.scale;
    const float alpha = 0.85f * strength * style.opacity / 100.f;
    d.gradient(0, 0, across, bar_height, {0.10f, 0.10f, 0.155f, alpha}, {0.22f, 0.14f, 0.25f, alpha}, true);
    d.rect(0, 0, across, 1, pink.alpha(strength));

    float x = (across - total) / 2;
    constexpr float middle = bar_height / 2;
    for (const auto& hint : hints) {
        if (!shown(hint))
            continue;
        d.text(hint.label, x, middle, label_size, white.alpha(strength), VISE_TEXT_ALIGN_LEFT, Face::display);
        x += d.measure(hint.label, label_size, Face::display);
        each_key(hint, [&](std::string_view key) {
            const float w = key_width(d, key);
            x += key_gap;
            d.rect(x, middle - 13, w, 26, white.alpha(strength));
            d.text(key, x + w / 2, middle, key_size, ink.alpha(strength), VISE_TEXT_ALIGN_CENTER, Face::strong);
            x += w;
        });
        x += hint_gap;
    }
    type.flush(api);
}

void CameraBar::hide(const vise_draw_api_v1& api) noexcept
{
    if (!visible)
        return;
    type.release(api);
    visible = false;
}

}
