#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

enum class SpeedUnit : std::uint8_t { kmh, mph };
enum class DashSpot : std::uint8_t { bottom_right, bottom_middle, top_right };

struct SpeedometerOptions {
    bool shown = false;
    SpeedUnit unit = SpeedUnit::kmh;
    DashSpot spot = DashSpot::bottom_right;

    bool operator==(const SpeedometerOptions&) const = default;
};

inline constexpr std::array<std::string_view, 2> unit_names{"km/h", "mph"};
inline constexpr std::array<std::string_view, 3> dash_spot_names{"Bottom right", "Bottom middle", "Top right"};

constexpr float in_unit(float meters_per_second, SpeedUnit unit) noexcept
{
    return meters_per_second * (unit == SpeedUnit::mph ? 2.2369363f : 3.6f);
}

}
