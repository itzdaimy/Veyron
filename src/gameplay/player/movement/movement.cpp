#include "movement.hpp"
#include "motion.hpp"
#include "run_speed.hpp"

#include <algorithm>

namespace veyron {

using namespace vise::natives;

void Movement::update(vise::Host host, int speed_percent, ToggleSet toggles, std::uint64_t now,
                      float time_scale) noexcept
{
    const float seconds = std::min(static_cast<float>(now - updated_at) / 1000, 0.1f) * time_scale;
    updated_at = now;
    const bool fast = speed_percent > run_speed::normal;
    const bool jumps = (toggles & bit(Toggle::super_jump)) != 0;
    const bool steady = (toggles & bit(Toggle::no_ragdoll)) != 0;
    if (!fast && !jumps && !steady && !running.active())
        return reset();

    const vise::game::NativeInvoker game(host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    if (ped != last_ped)
        reset();
    last_ped = ped;
    const bool on_foot = available(game, ped) && game.call<bool>(PED::IS_PED_ON_FOOT, ped);
    if (!on_foot)
        reset();

    if (fast && on_foot)
        running.update(game, ped, speed_percent / 100.f, seconds);
    else if (running.active())
        running.stop(game);
    if (jumps && on_foot)
        jump.update(game, ped, seconds);
    else
        jump.stop();
    if (steady && on_foot && !jump.active())
        landing.update(game, ped, seconds);
}

void Movement::reset() noexcept
{
    jump.stop();
    landing = {};
}

}
