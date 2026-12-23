#pragma once

#include <array>
#include <cstdint>

namespace veyron {

struct TuningOptions {
    std::uint16_t power = 100;
    std::uint8_t top_speed = 0;

    bool operator==(const TuningOptions&) const = default;
};

inline constexpr std::array<std::uint16_t, 6> power_levels{100, 150, 200, 300, 500, 1000};
inline constexpr std::array<std::uint8_t, 5> top_speed_levels{0, 25, 50, 75, 100};

}
