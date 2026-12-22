#pragma once

#include "gameplay/toggle.hpp"
#include "options.hpp"

#include <cstdint>

#include <vise_game.hpp>

namespace veyron {

class WorldEffects {
public:
    void update(vise::Host host, WorldOptions wanted, ToggleSet toggles, std::uint64_t now) noexcept;
    float time_scale() const noexcept { return applied.speed / 100.f; }

private:
    void freeze(vise::game::World world, ToggleSet toggles) noexcept;
    void change_wind(vise::game::World world, std::uint8_t wind) noexcept;
    void change_speed(vise::game::World world, std::uint8_t speed) noexcept;
    void raise_traffic_cap(vise::game::Population population) noexcept;
    void hold_density(vise::game::Population population) const noexcept;

    WorldOptions requested;
    WorldOptions applied;
    ToggleSet requested_toggles = 0;
    ToggleSet frozen = 0;
    bool cap_raised = false;
    std::uint64_t next = 0;
};

}
