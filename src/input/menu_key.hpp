#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

namespace veyron {

inline constexpr std::uint8_t default_menu_key = 0x72;

std::optional<std::uint8_t> find_menu_key(std::string_view name) noexcept;
std::string_view menu_key_name(std::uint8_t key) noexcept;

}
