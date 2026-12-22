#include "symbols.hpp"
#include "icons/shapes.hpp"

#include <algorithm>
#include <cstdio>

namespace veyron::ui {

static bool teleporting(Tool tool) noexcept
{
    return tool == Tool::waypoint || tool == Tool::location || tool == Tool::undo_teleport;
}

static std::string_view waiting_for(Tool tool) noexcept
{
    if (tool == Tool::set_weather)
        return "Changing weather";
    return teleporting(tool) ? "Teleporting" : "Checking heat";
}

static bool success(ToolResult result) noexcept
{
    switch (result) {
    case ToolResult::repaired:
    case ToolResult::cleared:
    case ToolResult::time_set:
    case ToolResult::stars_only:
    case ToolResult::teleported:
    case ToolResult::washed:
    case ToolResult::spawned:
    case ToolResult::pinned:
    case ToolResult::unpinned:
    case ToolResult::healed:
    case ToolResult::wanted_set:
    case ToolResult::money_changed:
    case ToolResult::ammo_refilled:
    case ToolResult::weather_set:
    case ToolResult::update_installed:
        return true;
    default:
        return false;
    }
}

static std::string_view written(const char* buffer, int length, std::size_t size) noexcept
{
    return {buffer, length > 0 ? std::min(static_cast<std::size_t>(length), size - 1) : 0};
}

static std::string_view message(const Menu& menu, const Row& row, char* buffer, std::size_t size) noexcept
{
    switch (menu.result) {
    case ToolResult::repaired: return "Vehicle repaired";
    case ToolResult::washed: return "Vehicle washed";
    case ToolResult::cleared: return "Wanted level and heat cleared";
    case ToolResult::checking: return waiting_for(row.tool);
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
    case ToolResult::spawning: return "Spawning";
    case ToolResult::spawned:
        if (const auto* entry = catalog::vehicle(menu.spawned)) {
            const int length = std::snprintf(buffer, size, "Spawned %.*s", static_cast<int>(entry->name.size()),
                                             entry->name.data());
            return written(buffer, length, size);
        }
        return "Spawned";
    case ToolResult::model_timeout: return "The model didn't load";
    case ToolResult::spawn_failed: return "Spawn failed";
    case ToolResult::lost_track: return "Spawned, but lost track of it";
    case ToolResult::spawn_unavailable: return "Needs VISE vehicle spawning";
    case ToolResult::needs_keyboard: return "Search needs a keyboard";
    case ToolResult::pinned: return "Pinned to favorites";
    case ToolResult::unpinned: return "Removed from favorites";
    case ToolResult::favorites_full: return "Favorites are full";
    case ToolResult::healed: return "Health and armor restored";
    case ToolResult::wanted_set: return "Wanted level set";
    case ToolResult::wanted_blocked: return "Turn off Never wanted first";
    case ToolResult::money_changed:
        if (menu.balance != money::unknown) {
            const auto name = money::info(menu.account).name;
            const int length = std::snprintf(buffer, size, "%.*s: %s", static_cast<int>(name.size()), name.data(),
                                             money::format(menu.balance).data());
            return written(buffer, length, size);
        }
        return "Balance updated";
    case ToolResult::money_full: return "That account is full";
    case ToolResult::money_empty: return "That account is empty";
    case ToolResult::money_busy: return "Still processing, try again";
    case ToolResult::money_unavailable: return "Needs a newer VISE";
    case ToolResult::ammo_refilled: return "Ammo refilled";
    case ToolResult::no_ammo: return "Nothing to refill";
    case ToolResult::weather_set: return "Weather set";
    case ToolResult::weather_refused: return "The game refused that weather";
    case ToolResult::downloading: return "Downloading";
    case ToolResult::update_installed: return "Installed. Restart the game to use it.";
    case ToolResult::update_cancelled: return "Download cancelled";
    case ToolResult::update_failed: return "Download failed, try again";
    case ToolResult::update_damaged: return "Download was damaged, try again";
    case ToolResult::update_blocked: return "Couldn't replace Veyron.asi";
    case ToolResult::none: return row.note;
    }
    return {};
}

void tool_note(const Drawing& d, const Menu& menu, const Row& row, float y) noexcept
{
    char buffer[64];
    const auto text = message(menu, row, buffer, sizeof(buffer));
    const bool waiting = menu.result == ToolResult::checking || menu.result == ToolResult::spawning ||
                         menu.result == ToolResult::downloading;
    if (menu.result == ToolResult::none || waiting) {
        d.text(text, 22, y, 16, muted, VISE_TEXT_ALIGN_LEFT, Face::body);
        if (waiting) {
            d.rect(164, y - 2, 194, 4, white.alpha(0.2f));
            if (menu.progress)
                d.rect(164, y - 2, 1.94f * menu.progress, 4, pink);
        }
        return;
    }
    const bool good = success(menu.result);
    const Color accent = good ? Color{0.56f, 0.95f, 0.81f} : pink;
    d.icon(good ? shapes::tick : shapes::notice, 30, y, 22, accent);
    d.text(text, 47, y, text.size() > 34 ? 15.f : 17.f, white);
}

}
