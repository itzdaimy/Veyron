#pragma once

#include "gameplay/weapons/catalog/weapons.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string_view>

namespace veyron {

struct Loadout {
    static constexpr std::size_t capacity = 10;

    std::array<std::uint32_t, capacity> weapons{};
    std::uint8_t count = 0;

    constexpr Loadout() noexcept = default;
    constexpr Loadout(std::initializer_list<std::uint32_t> hashes) noexcept
    {
        for (const auto hash : hashes)
            weapons[count++] = hash;
    }

    bool operator==(const Loadout&) const = default;

    const std::uint32_t* begin() const noexcept { return weapons.data(); }
    const std::uint32_t* end() const noexcept { return weapons.data() + count; }
    bool empty() const noexcept { return count == 0; }
    bool contains(std::uint32_t weapon) const noexcept { return std::find(begin(), end(), weapon) != end(); }

    bool uses(arsenal::Place place) const noexcept
    {
        return std::any_of(begin(), end(), [place](std::uint32_t hash) {
            const auto* weapon = arsenal::find(hash);
            return weapon && arsenal::place_of(weapon->kind) == place;
        });
    }

    bool add(std::uint32_t weapon) noexcept
    {
        if (count == capacity || !arsenal::find(weapon) || contains(weapon))
            return false;
        weapons[count++] = weapon;
        return true;
    }
};

struct Preset {
    std::string_view name;
    Loadout loadout;
};

inline constexpr std::size_t own_loadouts = 3;
using Loadouts = std::array<Loadout, own_loadouts>;

inline constexpr std::array presets{
    Preset{"Assault", {0x5DD5E66D, 0x298D4E30, 0x5875B5DC, 0xA96D4140, 0x4969611C, 0xC24E18BF}},
    Preset{"Close quarters", {0x2E40179C, 0x9B877501, 0x5875B5DC, 0xED6E6008, 0x517AB3F0}},
    Preset{"Marksman", {0xF6F083A9, 0xACBF3E81, 0x5875B5DC, 0xA96D4140, 0x6B992EEE, 0x82ACE2D4}},
    Preset{"Heavy", {0xD1882243, 0x1FEF3CBD, 0x5875B5DC, 0x40C2BFB8, 0x027DF103, 0x25EAE03C}}
};

inline constexpr std::size_t loadout_choices = own_loadouts + presets.size();

inline const Loadout& loadout(const Loadouts& own, std::size_t choice) noexcept
{
    return choice < own.size() ? own[choice] : presets[choice - own.size()].loadout;
}

}
