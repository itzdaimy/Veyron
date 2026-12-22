#pragma once

#include <vise_game.hpp>

#include <optional>

namespace veyron {

class Landing {
public:
    void update(vise::game::NativeInvoker game, vise::NativeHandle ped, float seconds) noexcept;

private:
    std::optional<float> height;
    float highest = 0;
    float waited = 0;
    bool airborne = false;
    bool landed = false;
};

}
