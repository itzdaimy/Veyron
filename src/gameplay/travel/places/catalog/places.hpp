#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace veyron::places {

enum class Kind : std::uint8_t { guns, garages, homes, clothing, gyms, tattoos, pawn, banks, gas, food, shops };

struct Place {
    std::string_view name;
    Kind kind;
    float x;
    float y;
    float z;
};

inline constexpr std::array<std::string_view, 11> kind_names{
    "Gun stores", "Pay 'n' Spray & garages", "Safehouses & properties", "Clothing", "Gyms", "Tattoos",
    "Pawn shops & jewelers", "Banks", "Gas stations", "Food & drinks", "Shops"
};

inline constexpr std::uint16_t nowhere = 0xFFFF;

std::span<const Place> all() noexcept;
std::span<const Place> of(Kind kind) noexcept;

inline const Place* place(std::uint16_t index) noexcept
{
    const auto known = all();
    return index < known.size() ? &known[index] : nullptr;
}

inline std::string_view short_name(const Place& place) noexcept
{
    constexpr std::size_t longest = 28;
    return place.name.size() > longest ? place.name.substr(0, place.name.find(" - ")) : place.name;
}

}
