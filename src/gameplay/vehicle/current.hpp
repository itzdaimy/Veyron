#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <optional>

namespace veyron {

ToolResult current_vehicle(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::NativeHandle& vehicle) noexcept;
std::optional<vise::NativeHandle> body_of(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;

}
