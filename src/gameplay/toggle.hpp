#pragma once

#include <cstdint>

namespace veyron {

enum class Toggle : std::uint8_t {
    none, god_mode, never_wanted, infinite_stamina, vehicle_god_mode, auto_flip,
    invisible, no_ragdoll, infinite_focus, infinite_breath, cops_ignore, everyone_ignore, super_jump,
    infinite_ammo, no_reload, freeze_time, freeze_weather, drift_mode,
    nitrous, bulletproof_tires, infinite_fuel, no_crimes
};

using ToggleSet = std::uint32_t;

constexpr ToggleSet bit(Toggle toggle) noexcept
{
    return toggle == Toggle::none ? ToggleSet{0}
                                  : ToggleSet{1} << (static_cast<unsigned>(toggle) - 1);
}

}
