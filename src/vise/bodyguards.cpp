#include "bodyguards.hpp"

namespace veyron {

ToolResult run_squad_tool(vise::Host host, Squad& squad, const GuardOptions& options, Tool tool,
                          std::uint64_t now) noexcept
{
    switch (tool) {
    case Tool::hire_guard: return squad.hire(host, options, now);
    case Tool::bring_guards: return squad.bring(host);
    case Tool::heal_guards: return squad.heal(host);
    case Tool::dismiss_guards: return squad.dismiss(host);
    default: return ToolResult::none;
    }
}

bool update_squad(vise::Host host, Squad& squad, Menu& menu, bool settled, std::uint64_t now) noexcept
{
    const auto result = squad.update(host, menu.preferences.guards, settled, now);
    if (result == ToolResult::guard_unarmed)
        host.log(VISE_LOG_WARN, "Veyron: a bodyguard didn't get the chosen weapon");
    const bool changed = menu.guards != squad.size();
    menu.guards = static_cast<std::uint8_t>(squad.size());
    if (result != ToolResult::none) {
        menu.result = result;
        menu.progress = 0;
    } else if (menu.result == ToolResult::hiring) {
        menu.progress = static_cast<std::uint8_t>(squad.progress());
    }
    return changed || result != ToolResult::none || menu.result == ToolResult::hiring;
}

}
