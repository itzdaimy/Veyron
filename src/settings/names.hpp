#pragma once

#include "gameplay/camera/options.hpp"
#include "gameplay/player/bodyguards/options.hpp"
#include "gameplay/toggle.hpp"
#include "gameplay/vehicle/autopilot/options.hpp"
#include "gameplay/vehicle/speed/options.hpp"
#include "gameplay/weapons/options.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace veyron {

inline constexpr std::pair<std::string_view, Toggle> toggle_names[] = {
    {"god_mode", Toggle::god_mode},
    {"never_wanted", Toggle::never_wanted},
    {"infinite_stamina", Toggle::infinite_stamina},
    {"vehicle_god_mode", Toggle::vehicle_god_mode},
    {"auto_flip", Toggle::auto_flip},
    {"invisible", Toggle::invisible},
    {"no_ragdoll", Toggle::no_ragdoll},
    {"infinite_focus", Toggle::infinite_focus},
    {"infinite_breath", Toggle::infinite_breath},
    {"cops_ignore", Toggle::cops_ignore},
    {"everyone_ignore", Toggle::everyone_ignore},
    {"super_jump", Toggle::super_jump},
    {"infinite_ammo", Toggle::infinite_ammo},
    {"no_reload", Toggle::no_reload},
    {"drift_mode", Toggle::drift_mode},
    {"nitrous", Toggle::nitrous},
    {"bulletproof_tires", Toggle::bulletproof_tires},
    {"infinite_fuel", Toggle::infinite_fuel},
    {"no_crimes", Toggle::no_crimes},
    {"freeze_time", Toggle::freeze_time},
    {"freeze_weather", Toggle::freeze_weather}
};

inline constexpr ToggleSet session_toggles = bit(Toggle::freeze_time) | bit(Toggle::freeze_weather);

Toggle find_toggle(std::string_view name) noexcept;
std::string_view ammo_name(SpecialAmmo ammo) noexcept;
void read_ammo(std::string_view text, SpecialAmmo& ammo) noexcept;
std::string_view style_name(DriveStyle style) noexcept;
DriveStyle find_style(std::string_view name) noexcept;
std::string_view unit_name(SpeedUnit unit) noexcept;
void read_unit(std::string_view text, SpeedUnit& unit) noexcept;
std::string_view dash_name(DashSpot spot) noexcept;
void read_dash(std::string_view text, DashSpot& spot) noexcept;
std::string_view camera_speed_name(CameraSpeed speed) noexcept;
void read_camera_speed(std::string_view text, CameraSpeed& speed) noexcept;
std::string_view guard_kind_name(GuardKind kind) noexcept;
void read_guard_kind(std::string_view text, GuardKind& kind) noexcept;
std::string_view guard_weapon_name(GuardWeapon weapon) noexcept;
void read_guard_weapon(std::string_view text, GuardWeapon& weapon) noexcept;
void read_run_speed(std::string_view text, std::uint16_t& speed) noexcept;

template <typename Value, std::size_t Size>
void read_level(std::string_view text, const std::array<Value, Size>& levels, Value& value) noexcept
{
    Value level{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, level);
    if (result.ec == std::errc{} && result.ptr == end && std::find(levels.begin(), levels.end(), level) != levels.end())
        value = level;
}

}
