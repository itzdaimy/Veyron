#pragma once

#include "gameplay/result.hpp"

#include <vise.hpp>

namespace veyron {

ToolResult check_player(vise::Host host, vise::NativeHandle& ped, bool allow_mission = false) noexcept;

}
