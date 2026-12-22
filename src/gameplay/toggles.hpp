#pragma once

#include "player/toggles.hpp"
#include "toggle.hpp"

#include <cstdint>

#include <vise.hpp>

namespace veyron {

class Toggles {
public:
    void update(vise::Host host, ToggleSet wanted, std::uint64_t now) noexcept;
    ToggleSet applied() const noexcept { return player.applied() | active; }

private:
    void update_vehicle(vise::Host host, vise::NativeHandle current, ToggleSet wanted, std::uint64_t now) noexcept;
    void watch_vehicle_collision(vise::Host host) noexcept;
    PlayerToggles player;
    ToggleSet active = 0;
    ToggleSet requested = 0;
    vise::NativeHandle protected_vehicle{};
    std::uint64_t next = 0;
    std::uint64_t rolled_since = 0;
    bool rolling = false;
    bool repair_pending = false;
    bool colliding = false;
};

}
