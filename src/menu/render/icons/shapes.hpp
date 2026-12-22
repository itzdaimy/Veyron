#pragma once

#include "menu/model/row.hpp"

#include <string_view>

namespace veyron::ui::shapes {

inline constexpr float grid = 24;

std::string_view row(Icon icon) noexcept;

inline constexpr std::string_view chevron_left = "M15 6 L9 12 L15 18";
inline constexpr std::string_view chevron_right = "M9 6 L15 12 L9 18";
inline constexpr std::string_view tick = "M4.5 12.5 L9.5 17.5 L19.5 7";
inline constexpr std::string_view notice = "M21 12 A9 9 0 0 1 3 12 A9 9 0 0 1 21 12 Z M12 11.5 L12 16.2 M12 7.8 L12 7.9";
inline constexpr std::string_view disc = "|M24 12 A12 12 0 0 1 0 12 A12 12 0 0 1 24 12 Z";
inline constexpr std::string_view cross = "M8 8 L16 16 M16 8 L8 16";
inline constexpr std::string_view circle = "M16.8 12 A4.8 4.8 0 0 1 7.2 12 A4.8 4.8 0 0 1 16.8 12 Z";
inline constexpr std::string_view square = "M8 8 L16 8 L16 16 L8 16 Z";
inline constexpr std::string_view pinned =
    "|M12 3.3 L14.6 9.3 L21.1 9.9 L16.2 14.3 L17.6 20.7 L12 17.3 L6.4 20.7 L7.8 14.3 L2.9 9.9 L9.4 9.3 Z";

}
