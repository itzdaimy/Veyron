#include "health.hpp"
#include "gameplay/natives.hpp"

#include <algorithm>

namespace veyron {

using vise::game::Ped;
using namespace vise::natives;

bool refill_armor(vise::game::NativeInvoker game, vise::NativeHandle handle) noexcept
{
    const Ped ped(game, handle);
    bool limited = false;
    bool complete = true;
    for (std::int32_t zone = 0; zone < Ped::kArmourZoneCount; ++zone) {
        const auto maximum = read_float(game, PED::_GET_PED_MAX_ARMOUR_ON_BODY_PART, handle, zone);
        if (!maximum || *maximum <= 0)
            continue;
        limited = true;
        complete = ped.set_armour_zone(zone, *maximum) && complete;
    }
    return limited ? complete : ped.set_armour_all_zones(100.f);
}

ToolResult heal(vise::game::NativeInvoker game, vise::NativeHandle handle) noexcept
{
    constexpr std::int32_t least_health = 200;
    const Ped ped(game, handle);
    const auto maximum = read_int(game, PED::GET_PED_MAX_HEALTH, handle);
    if (!maximum || !ped.set_health(std::max(*maximum, least_health)))
        return ToolResult::unavailable;
    return refill_armor(game, handle) ? ToolResult::healed : ToolResult::unconfirmed;
}

}
