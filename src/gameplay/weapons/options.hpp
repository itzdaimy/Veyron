#pragma once

#include <array>
#include <cstdint>

namespace veyron {

enum class SpecialAmmo : std::uint8_t { off, explosive, fire };

struct WeaponOptions {
    std::uint8_t damage = 1;
    SpecialAmmo ammo = SpecialAmmo::off;

    bool operator==(const WeaponOptions&) const = default;
};

inline constexpr std::array<std::uint8_t, 6> damage_levels{1, 2, 5, 10, 50, 100};
inline constexpr std::array special_ammos{SpecialAmmo::off, SpecialAmmo::explosive, SpecialAmmo::fire};

}
