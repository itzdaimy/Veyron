#pragma once

#include "gameplay/toggle.hpp"
#include "landing.hpp"
#include "running.hpp"
#include "super_jump.hpp"

#include <cstdint>

namespace veyron {

class Movement {
public:
    void update(vise::Host host, int speed_percent, ToggleSet toggles, std::uint64_t now,
                float time_scale = 1) noexcept;
    ToggleSet safeguards() const noexcept
    {
        return jump.active() ? bit(Toggle::god_mode) | bit(Toggle::no_ragdoll) : 0;
    }

private:
    void reset() noexcept;

    Running running;
    SuperJump jump;
    Landing landing;
    vise::NativeHandle last_ped{};
    std::uint64_t updated_at = 0;
};

}
