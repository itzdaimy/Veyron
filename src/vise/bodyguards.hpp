#pragma once

#include "gameplay/player/bodyguards/squad.hpp"
#include "menu/menu.hpp"

#include <vise.hpp>

namespace veyron {

ToolResult run_squad_tool(vise::Host host, Squad& squad, const GuardOptions& options, Tool tool,
                          std::uint64_t now) noexcept;
bool update_squad(vise::Host host, Squad& squad, Menu& menu, bool settled, std::uint64_t now) noexcept;

}
