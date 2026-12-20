#include "symbols.hpp"

namespace veyron::ui {

static std::string_view message(const Menu& menu) noexcept
{
    switch (menu.result) {
    case ToolResult::repaired: return "Vehicle repaired";
    case ToolResult::cleared: return "Wanted level and heat cleared";
    case ToolResult::checking: return "Checking heat";
    case ToolResult::timed_out: return "Heat check timed out";
    case ToolResult::heat_unavailable: return "Heat clear unavailable";
    case ToolResult::stars_only: return "Stars cleared. No heat found.";
    case ToolResult::time_set: return "Time set";
    case ToolResult::no_vehicle: return "Enter a vehicle first";
    case ToolResult::no_wanted: return "No stars or heat found";
    case ToolResult::in_mission: return "Free roam only";
    case ToolResult::no_player: return "Player unavailable";
    case ToolResult::unavailable: return "Unavailable right now";
    case ToolResult::incomplete: return "Repair incomplete";
    case ToolResult::unconfirmed: return "Could not confirm the change";
    case ToolResult::none:
        switch (menu.selected_tool()) {
        case Tool::none: return {};
        case Tool::repair: return "Fix your current vehicle and its tires.";
        case Tool::clear_wanted: return "Clear stars and lingering police heat.";
        case Tool::set_time: return "Use Left or Right to choose the hour.";
        }
    }
    return {};
}

void tool_note(const Drawing& d, const Menu& menu, float y) noexcept
{
    const bool success = menu.result == ToolResult::repaired || menu.result == ToolResult::cleared ||
                         menu.result == ToolResult::time_set || menu.result == ToolResult::stars_only;
    if (menu.result == ToolResult::none || menu.result == ToolResult::checking) {
        d.text(message(menu), 22, y, 17, muted);
        if (menu.result == ToolResult::checking) {
            d.rect(164, y - 2, 194, 4, white.alpha(0.2f), 2);
            if (menu.heat_progress)
                d.rect(164, y - 2, 1.94f * menu.heat_progress, 4, pink, 2);
        }
        return;
    }
    const Color accent = success ? Color{0.56f, 0.95f, 0.81f} : pink;
    if (success) {
        d.path({{23, y}, {28, y + 5}, {37, y - 5}}, accent, 2.5f);
    } else {
        d.arc(30, y, 8, 0, 6.29f, accent, 1.8f);
        d.circle(30, y - 3.5f, 1.2f, accent);
        d.rect(29, y - 1, 2, 5, accent);
    }
    d.text(message(menu), 47, y, 18, white);
}

}
