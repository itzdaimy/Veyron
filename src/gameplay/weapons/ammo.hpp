#pragma once

#include "loadout/loadout.hpp"

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

bool carrying(vise::game::NativeInvoker game, vise::NativeHandle ped, std::uint32_t weapon) noexcept;
Loadout carried_weapons(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;
bool fill_ammo(vise::game::NativeInvoker game, vise::NativeHandle ped, std::uint32_t weapon) noexcept;
ToolResult fill_all_ammo(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;

}
