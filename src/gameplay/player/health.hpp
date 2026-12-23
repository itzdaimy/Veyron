#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

namespace veyron {

bool refill_armor(vise::game::NativeInvoker game, vise::NativeHandle handle) noexcept;
ToolResult heal(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;

}
