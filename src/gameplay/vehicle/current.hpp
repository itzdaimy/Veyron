#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

namespace veyron {

ToolResult current_vehicle(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::NativeHandle& vehicle) noexcept;

}
