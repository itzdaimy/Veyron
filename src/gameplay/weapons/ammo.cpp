#include "ammo.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

bool carrying(NativeInvoker game, NativeHandle ped, std::uint32_t weapon) noexcept
{
    return game.call<bool>(WEAPON::IS_PED_CARRYING_WEAPON, ped, weapon);
}

Loadout carried_weapons(NativeInvoker game, NativeHandle ped) noexcept
{
    Loadout carried;
    for (const auto& weapon : arsenal::weapons()) {
        if (carrying(game, ped, weapon.hash))
            carried.add(weapon.hash);
    }
    return carried;
}

bool fill_ammo(NativeInvoker game, NativeHandle ped, std::uint32_t weapon) noexcept
{
    const auto* known = arsenal::find(weapon);
    if (!known || known->kind == arsenal::Kind::melee)
        return false;
    const auto type = game.call<std::uint32_t>(WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON, ped, weapon);
    std::int32_t most = 0;
    if (!type || !game.call<bool>(WEAPON::GET_MAX_AMMO, ped, &most, weapon) || most <= 0)
        return false;
    return game.invoke_void(WEAPON::SET_PED_AMMO_BY_TYPE, ped, type, most, std::uint32_t{0});
}

ToolResult fill_all_ammo(NativeInvoker game, NativeHandle ped) noexcept
{
    bool filled = false;
    for (const auto weapon : carried_weapons(game, ped))
        filled = fill_ammo(game, ped, weapon) || filled;
    return filled ? ToolResult::ammo_refilled : ToolResult::no_ammo;
}

}
