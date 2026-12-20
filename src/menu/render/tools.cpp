#include "symbols.hpp"

namespace veyron::ui {

static bool teleporting(Tool tool) noexcept
{
    return tool == Tool::waypoint || tool == Tool::location || tool == Tool::undo_teleport;
}

static std::string_view toggle_message(Toggle toggle) noexcept
{
    switch (toggle) {
    case Toggle::none: return {};
    case Toggle::god_mode: return "Take no damage while this is on.";
    case Toggle::never_wanted: return "Stars never build up while this is on.";
    case Toggle::infinite_stamina: return "Sprint without running out of stamina.";
    case Toggle::vehicle_god_mode: return "Your current vehicle takes no damage.";
    case Toggle::auto_flip: return "Rights your vehicle after a rollover.";
    }
    return {};
}

static std::string_view message(const Menu& menu) noexcept
{
    switch (menu.result) {
    case ToolResult::repaired: return "Vehicle repaired";
    case ToolResult::cleared: return "Wanted level and heat cleared";
    case ToolResult::checking: return teleporting(menu.selected_tool()) ? "Teleporting" : "Checking heat";
    case ToolResult::teleported: return "Teleported";
    case ToolResult::no_waypoint: return "Set a map waypoint first";
    case ToolResult::no_ground: return "No ground found there";
    case ToolResult::no_undo: return "Nothing to undo yet";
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
        case Tool::none: return toggle_message(menu.selected_toggle());
        case Tool::repair: return "Fix your current vehicle and its tires.";
        case Tool::clear_wanted: return "Clear stars and lingering police heat.";
        case Tool::set_time: return "Use Left or Right to choose the hour.";
        case Tool::waypoint: return "Travel to the waypoint on your map.";
        case Tool::location: return "Use Left or Right to choose a place.";
        case Tool::undo_teleport: return "Go back to where you teleported from.";
        }
    }
    return {};
}

void tool_note(const Drawing& d, const Menu& menu, float y) noexcept
{
    const bool success = menu.result == ToolResult::repaired || menu.result == ToolResult::cleared ||
                         menu.result == ToolResult::time_set || menu.result == ToolResult::stars_only ||
                         menu.result == ToolResult::teleported;
    if (menu.result == ToolResult::none || menu.result == ToolResult::checking) {
        d.text(message(menu), 22, y, 16, muted, VISE_TEXT_ALIGN_LEFT, Face::body);
        if (menu.result == ToolResult::checking) {
            d.rect(164, y - 2, 194, 4, white.alpha(0.2f));
            if (menu.progress)
                d.rect(164, y - 2, 1.94f * menu.progress, 4, pink);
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
    d.text(message(menu), 47, y, 17, white);
}

}
