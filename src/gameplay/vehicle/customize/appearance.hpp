#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

inline constexpr std::uint8_t dirtiest = 10;
inline constexpr std::uint8_t unknown_dirt = 0xFF;

ToolResult set_dirt(vise::game::NativeInvoker game, vise::NativeHandle ped, int level) noexcept;
ToolResult randomize_plate(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;
std::uint8_t dirt_level(vise::Host host) noexcept;

}
