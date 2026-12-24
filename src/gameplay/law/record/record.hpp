#pragma once

#include "gameplay/result.hpp"
#include "temper.hpp"

#include <vise_game.hpp>

namespace veyron {

ToolResult clean_record(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;
ToolResult set_temper(vise::game::NativeInvoker game, Temper temper) noexcept;
Temper read_temper(vise::game::NativeInvoker game) noexcept;

}
