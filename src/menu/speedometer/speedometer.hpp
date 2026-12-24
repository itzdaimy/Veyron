#pragma once

#include "gameplay/vehicle/speed/options.hpp"
#include "menu/render/text/typesetter.hpp"

#include <vise.h>

namespace veyron {

struct Dash {
    SpeedometerOptions options;
    float speed = 0;
    std::uint8_t scale = 100;
    std::uint8_t opacity = 95;
};

class Speedometer {
public:
    void draw(const vise_draw_api_v1& api, const Dash& dash) noexcept;
    void hide(const vise_draw_api_v1& api) noexcept;

private:
    ui::Typesetter type;
    bool visible = false;
};

}
