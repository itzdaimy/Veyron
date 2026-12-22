#include "landing.hpp"
#include "motion.hpp"

#include <algorithm>

namespace veyron {

using namespace vise::natives;

void Landing::update(vise::game::NativeInvoker game, vise::NativeHandle ped, float seconds) noexcept
{
    constexpr float settle_time = 0.1f, stuck_time = 0.25f, stuck_step = 0.03f;

    const auto at = motion::position(game, ped);
    if (!at || motion::any(game, ped, {ENTITY::IS_ENTITY_IN_WATER, PED::IS_PED_SWIMMING, PED::IS_PED_DIVING,
                                       PED::IS_PED_CLIMBING, PED::IS_PED_VAULTING})) {
        *this = {};
        return;
    }
    const float step = height ? std::abs(at->z - *height) : 0.f;
    if (step > motion::teleport_step)
        *this = {};
    height = at->z;

    if (game.call<bool>(ENTITY::IS_ENTITY_IN_AIR, ped)) {
        highest = airborne || landed ? std::max(highest, at->z) : at->z;
        waited = airborne && step < stuck_step ? waited + seconds : 0;
        airborne = true;
        landed = false;
        if (highest - at->z < motion::high_fall || waited < stuck_time)
            return;
    } else {
        if (airborne) {
            landed = highest - at->z >= motion::high_fall;
            waited = 0;
        }
        airborne = false;
        if (!landed || (waited += seconds) < settle_time)
            return;
    }
    motion::stand_up(game, ped);
    *this = {};
}

}
