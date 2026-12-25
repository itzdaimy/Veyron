#pragma once

#include <vise_game.hpp>

namespace veyron {

bool is_police(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;
void enlist(vise::game::NativeInvoker game, vise::NativeHandle leader, vise::NativeHandle guard) noexcept;
void keep_loyal(vise::game::NativeInvoker game, vise::NativeHandle leader, vise::NativeHandle guard) noexcept;
void let_go(vise::game::NativeInvoker game, vise::NativeHandle guard) noexcept;

}
