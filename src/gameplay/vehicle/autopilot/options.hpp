#pragma once

#include <array>
#include <cstdint>

namespace veyron {

enum class DriveStyle : std::uint8_t { calm, fast };

struct DriveOptions {
    DriveStyle style = DriveStyle::calm;
    std::uint8_t speed = 80;

    bool operator==(const DriveOptions&) const = default;
};

inline constexpr std::array drive_styles{DriveStyle::calm, DriveStyle::fast};
inline constexpr std::array<std::uint8_t, 9> drive_speeds{40, 60, 80, 100, 120, 140, 160, 180, 200};

}
