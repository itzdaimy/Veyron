#pragma once

#include "input/menu_key.hpp"
#include "input/navigation.hpp"
#include "menu/render/text/typesetter.hpp"

#include <vise.h>

namespace veyron {

struct BarStyle {
    Prompts prompts = Prompts::keyboard;
    std::uint8_t scale = 100;
    std::uint8_t opacity = 95;
    bool lens = true;
    std::uint8_t menu_key = default_menu_key;
};

class CameraBar {
public:
    void draw(const vise_draw_api_v1& api, const BarStyle& style, float strength) noexcept;
    void hide(const vise_draw_api_v1& api) noexcept;

private:
    ui::Typesetter type;
    bool visible = false;
};

}
