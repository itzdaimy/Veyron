#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

namespace veyron {

ToolResult heal(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;

}
