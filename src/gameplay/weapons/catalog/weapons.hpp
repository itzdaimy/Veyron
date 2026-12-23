#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace veyron::arsenal {

enum class Kind : std::uint8_t { pistol, revolver, smg, shotgun, rifle, sniper, heavy, melee, thrown };
enum class Place : std::uint8_t { long_gun, handgun, melee, thrown };

struct Weapon {
    std::uint32_t hash;
    std::string_view name;
    Kind kind;
};

inline constexpr std::array<std::string_view, 8> kind_names{
    "Pistols", "Revolvers", "SMGs", "Shotguns", "Rifles", "Snipers", "Heavy & launchers", "Melee"
};

std::span<const Weapon> weapons() noexcept;
std::span<const Weapon> weapons(Kind kind) noexcept;
const Weapon* find(std::uint32_t hash) noexcept;

constexpr Place place_of(Kind kind) noexcept
{
    switch (kind) {
    case Kind::pistol:
    case Kind::revolver: return Place::handgun;
    case Kind::melee: return Place::melee;
    case Kind::thrown: return Place::thrown;
    default: return Place::long_gun;
    }
}

}
