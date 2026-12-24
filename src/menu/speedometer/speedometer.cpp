#include "speedometer.hpp"
#include "menu/render/drawing.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace veyron {

using namespace ui;

static constexpr float dash_width = 236;
static constexpr float dash_height = 92;
static constexpr float margin = 40;
static constexpr float digit_size = 70;

static Point corner(const vise_draw_api_v1& api, DashSpot spot, float scale) noexcept
{
    const float right = api.viewport_width - (dash_width + margin) * scale;
    const float bottom = api.viewport_height - (dash_height + margin) * scale;
    switch (spot) {
    case DashSpot::bottom_middle: return {(api.viewport_width - dash_width * scale) / 2, bottom};
    case DashSpot::top_right: return {right, margin * scale};
    default: return {right, bottom};
    }
}

static float digit_width(const Drawing& d) noexcept
{
    constexpr std::string_view digits = "0123456789";
    float widest = 0;
    for (std::size_t i = 0; i < digits.size(); ++i)
        widest = std::max(widest, d.measure(digits.substr(i, 1), digit_size, Face::display));
    return widest;
}

void Speedometer::draw(const vise_draw_api_v1& api, const Dash& dash) noexcept
{
    visible = true;
    const float scale = std::min(api.viewport_width / 1600.f, api.viewport_height / 1080.f) * dash.scale / 100.f;
    const auto at = corner(api, dash.options.spot, scale);
    const Drawing d{api, std::round(at.x), std::round(at.y), scale, &type, true};
    const float alpha = 0.85f * dash.opacity / 100.f;
    d.gradient(0, 0, dash_width, dash_height, {0.10f, 0.10f, 0.155f, alpha}, {0.22f, 0.14f, 0.25f, alpha}, true);
    d.gradient(0, dash_height - 3, dash_width, 3, pink.alpha(0.1f), pink);

    const auto unit = dash.options.unit == SpeedUnit::mph ? std::string_view("MPH") : std::string_view("KM/H");
    d.text(unit, dash_width - 18, 62, 22, pink, VISE_TEXT_ALIGN_RIGHT, Face::display);

    std::array<char, 8> number{};
    const int length = std::snprintf(number.data(), number.size(), "%d",
                                     static_cast<int>(std::lround(in_unit(dash.speed, dash.options.unit))));
    const float step = digit_width(d);
    float middle = dash_width - 80 - step * (static_cast<float>(length) - 0.5f);
    for (int i = 0; i < length; ++i, middle += step)
        d.text({number.data() + i, 1}, middle, 43, digit_size, white, VISE_TEXT_ALIGN_CENTER, Face::display);
    type.flush(api);
}

void Speedometer::hide(const vise_draw_api_v1& api) noexcept
{
    if (!visible)
        return;
    type.release(api);
    visible = false;
}

}
