#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

enum class CameraSpeed : std::uint8_t { slow, normal, fast, very_fast };

struct CameraOptions {
    CameraSpeed speed = CameraSpeed::normal;
    std::uint8_t fov = 60;

    bool operator==(const CameraOptions&) const = default;
};

inline constexpr std::array<std::string_view, 4> camera_speed_names{"Slow", "Normal", "Fast", "Very fast"};
inline constexpr std::array camera_speeds{CameraSpeed::slow, CameraSpeed::normal, CameraSpeed::fast,
                                          CameraSpeed::very_fast};

inline constexpr std::string_view name_of(CameraSpeed speed) noexcept
{
    return camera_speed_names[static_cast<std::size_t>(speed)];
}

inline constexpr int narrowest_fov = 20;
inline constexpr int widest_fov = 110;
inline constexpr std::uint8_t frozen_world_speed = 1;

}
