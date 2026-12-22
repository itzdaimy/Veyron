#pragma once

#include <array>
#include <cstdint>

namespace veyron {

struct WorldOptions {
    std::uint8_t wind = 0;
    std::uint8_t speed = 100;
    std::uint16_t traffic = 100;
    std::uint16_t people = 100;

    bool operator==(const WorldOptions&) const = default;
};

inline constexpr std::array<std::uint8_t, 7> wind_levels{0, 2, 4, 6, 8, 10, 12};
inline constexpr std::array<std::uint8_t, 5> speed_levels{100, 75, 50, 25, 10};
inline constexpr std::array<std::uint16_t, 6> density_levels{0, 25, 50, 100, 200, 300};

}
