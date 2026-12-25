#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

enum class GuardKind : std::uint8_t {
    private_security, female_security, penthouse_security, bouncer, guardia, coast_guard, hitman, valentinas
};
enum class GuardWeapon : std::uint8_t { own, pistol, smg, rifle, shotgun };

struct GuardOptions {
    GuardKind kind = GuardKind::private_security;
    GuardWeapon weapon = GuardWeapon::own;
    bool god_mode = false;

    bool operator==(const GuardOptions&) const = default;
};

inline constexpr int most_guards = 7;
inline constexpr std::array<std::string_view, 8> guard_kind_names{
    "Private security", "Female security", "Penthouse security", "Bouncers",
    "Guardia", "Coast Guard", "Hitman", "Valentina's bodyguard"
};
inline constexpr std::array<std::string_view, 5> guard_weapon_names{"Their own", "Pistol", "SMG", "Rifle", "Shotgun"};

inline constexpr std::string_view name_of(GuardKind kind) noexcept
{
    return guard_kind_names[static_cast<std::size_t>(kind)];
}

inline constexpr std::string_view name_of(GuardWeapon weapon) noexcept
{
    return guard_weapon_names[static_cast<std::size_t>(weapon)];
}

}
