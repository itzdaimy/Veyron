#pragma once

#include "gameplay/toggle.hpp"

#include <vise_game.hpp>

namespace veyron {

class PlayerToggles {
public:
    void update(vise::game::NativeInvoker game, vise::NativeHandle current, ToggleSet wanted) noexcept;
    void hold(vise::game::NativeInvoker game) noexcept;
    ToggleSet applied() const noexcept { return active; }

private:
    void update_wanted_cap(vise::game::NativeInvoker game, bool on) noexcept;

    ToggleSet active = 0;
    vise::NativeHandle ped{};
    std::int32_t max_wanted = 0;
};

}
