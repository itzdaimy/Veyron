#include "symbols.hpp"
#include "icons/shapes.hpp"

#include <algorithm>
#include <cstdio>

namespace veyron::ui {

static bool teleporting(Tool tool) noexcept
{
    return tool == Tool::waypoint || tool == Tool::place || tool == Tool::location || tool == Tool::undo_teleport ||
           tool == Tool::to_my_car || tool == Tool::to_camera || tool == Tool::saved_location;
}

static std::string_view waiting_for(Tool tool) noexcept
{
    if (tool == Tool::set_weather)
        return "Changing weather";
    if (tool == Tool::bring_car)
        return "Moving your car";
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
    case ToolResult::weapon_ready:
    case ToolResult::loadout_ready:
    case ToolResult::loadout_saved:
    case ToolResult::armor_filled:
    case ToolResult::driving:
    case ToolResult::arrived:
    case ToolResult::took_over:
    case ToolResult::drive_stopped:
    case ToolResult::plate_changed:
    case ToolResult::plate_set:
    case ToolResult::plate_saved:
    case ToolResult::plate_removed:
    case ToolResult::performing:
    case ToolResult::animation_stopped:
    case ToolResult::car_brought:
    case ToolResult::car_replaced:
    case ToolResult::everything_off:
    case ToolResult::profile_loaded:
    case ToolResult::profile_saved:
    case ToolResult::profile_added:
    case ToolResult::profile_deleted:
    case ToolResult::profile_copied:
    case ToolResult::folder_opened:
    case ToolResult::update_installed:
    case ToolResult::link_copied:
    case ToolResult::record_cleaned:
    case ToolResult::temper_set:
    case ToolResult::part_fitted:
    case ToolResult::fully_upgraded:
    case ToolResult::stock_again:
    case ToolResult::paint_restored:
    case ToolResult::car_saved:
    case ToolResult::car_ready:
    case ToolResult::car_renamed:
    case ToolResult::car_deleted:
    case ToolResult::outfit_on:
    case ToolResult::clothes_back:
    case ToolResult::outfit_saved:
    case ToolResult::outfit_renamed:
    case ToolResult::outfit_deleted:
    case ToolResult::location_saved:
    case ToolResult::location_renamed:
    case ToolResult::location_deleted:
    case ToolResult::camera_stopped:
    case ToolResult::noclip_stopped:
    case ToolResult::guard_hired:
    case ToolResult::guards_brought:
    case ToolResult::guards_healed:
    case ToolResult::guards_gone:
    case ToolResult::map_revealed:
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
    case ToolResult::needs_newer_vise: return "Needs a newer VISE";
    case ToolResult::ammo_refilled: return "Ammo refilled";
    case ToolResult::no_ammo: return "Nothing to refill";
    case ToolResult::weather_set: return "Weather set";
    case ToolResult::weather_refused: return "The game refused that weather";
    case ToolResult::fetching: return "Getting weapons";
    case ToolResult::weapon_ready:
        if (const auto* weapon = arsenal::find(menu.weapon)) {
            const int length = std::snprintf(buffer, size, "Got %.*s", static_cast<int>(weapon->name.size()),
                                             weapon->name.data());
            return written(buffer, length, size);
        }
        return "Got it";
    case ToolResult::weapon_refused: return "The game didn't accept that";
    case ToolResult::loadout_ready: return "Loadout ready";
    case ToolResult::loadout_partial:
        return written(buffer, std::snprintf(buffer, size, "Got %d of %d weapons", menu.arrived, menu.expected), size);
    case ToolResult::loadout_empty: return "This loadout is empty";
    case ToolResult::loadout_saved: return "Loadout saved";
    case ToolResult::nothing_carried: return "You're not carrying any weapons";
    case ToolResult::armor_filled: return "Body armor filled";
    case ToolResult::driving: return "On the way. Steer to take over.";
    case ToolResult::arrived: return "You've arrived";
    case ToolResult::took_over: return "You're driving again";
    case ToolResult::drive_stopped: return "Stopped driving";
    case ToolResult::left_seat: return "Stopped, you left the driver's seat";
    case ToolResult::not_driving: return "Get in the driver's seat first";
    case ToolResult::cars_only: return "Cars and bikes only";
    case ToolResult::waypoint_gone: return "Stopped, the waypoint is gone";
    case ToolResult::stuck: return "Stopped, the car got stuck";
    case ToolResult::plate_changed: return "New number plate";
    case ToolResult::plate_set: {
        const int length = std::snprintf(buffer, size, "Plate set to %s", menu.preferences.plate.letters.data());
        return written(buffer, length, size);
    }
    case ToolResult::plate_saved: return "Plate saved";
    case ToolResult::plate_removed: return "Plate removed";
    case ToolResult::plate_refused: return "The plate didn't take, try again";
    case ToolResult::plate_missed: return "Spawned, plate didn't take";
    case ToolResult::no_plate: return "This vehicle has no plate";
    case ToolResult::type_plate_first: return "Type a plate first";
    case ToolResult::typing_needs_keyboard: return "Typing needs a keyboard";
    case ToolResult::needs_known_build: return "Needs GTA VI 1.0.2.1";
    case ToolResult::plates_off: return "Custom plates are off this session";
    case ToolResult::performing: return "Playing. Walk to stop.";
    case ToolResult::animation_stopped: return "Animation stopped";
    case ToolResult::not_performing: return "No animation is playing";
    case ToolResult::on_foot_only: return "Get out of the vehicle first";
    case ToolResult::car_brought: return "Here's your car";
    case ToolResult::car_replaced: return "Your car was gone. Here's a new one.";
    case ToolResult::no_last_car: return "You haven't been in a vehicle yet";
    case ToolResult::car_gone: return "Your car is gone";
    case ToolResult::car_taken: return "Someone else is driving it";
    case ToolResult::go_there_instead: return "Use Teleport \xE2\x80\xBA To my car";
    case ToolResult::everything_off: return "Everything is back to normal";
    case ToolResult::profile_loaded: return "Profile loaded";
    case ToolResult::profile_saved: return "Profile saved";
    case ToolResult::profile_added: return "Profile added";
    case ToolResult::profile_deleted: return "Profile deleted";
    case ToolResult::profile_copied: return "Copied. Paste it anywhere.";
    case ToolResult::profile_failed: return "Couldn't change the profile file";
    case ToolResult::profiles_full: return "You can keep up to 20 profiles";
    case ToolResult::confirm_delete: return "Press again to delete it";
    case ToolResult::no_profile_copied: return "There's no profile on the clipboard";
    case ToolResult::clipboard_busy: return "The clipboard is busy, try again";
    case ToolResult::folder_opened: return "Opened the folder";
    case ToolResult::folder_failed: return "Couldn't open the folder";
    case ToolResult::downloading: return "Downloading";
    case ToolResult::update_installed: return "Installed. Restart the game to use it.";
    case ToolResult::update_cancelled: return "Download cancelled";
    case ToolResult::update_failed: return menu.update.error.data();
    case ToolResult::link_copied: return "Link copied. Paste it in your browser.";
    case ToolResult::record_cleaned: return "Your record is clean";
    case ToolResult::temper_set: return "Criminal profile set";
    case ToolResult::story_character_only: return "Play as Jason or Lucia first";
    case ToolResult::fitting: return "Fitting parts";
    case ToolResult::still_fitting: return "Still fitting the last parts";
    case ToolResult::part_fitted:
    case ToolResult::outfit_on: return "It's on";
    case ToolResult::part_refused: return "This car didn't take that part";
    case ToolResult::some_parts:
        return written(buffer, std::snprintf(buffer, size, "%d of %d parts are on", menu.arrived, menu.expected), size);
    case ToolResult::fully_upgraded: return "Fully upgraded";
    case ToolResult::no_upgrades: return "This car has no upgrades";
    case ToolResult::stock_again: return "Back to stock";
    case ToolResult::nothing_changed: return "Nothing to put back";
    case ToolResult::reading_paints: return "Reading paints";
    case ToolResult::paint_refused: return "This car didn't take that paint";
    case ToolResult::paint_restored: return "Original paint is back";
    case ToolResult::paints_unreadable: return "Couldn't read the game's paints";
    case ToolResult::no_third_color: return "This car has no third color";
    case ToolResult::parts_off: return "Paint and parts are off this session";
    case ToolResult::needs_four_wheels: return "Needs four wheels";
    case ToolResult::stance_lowered: return "The game is lowering this car already";
    case ToolResult::stance_refused: return "Couldn't change these wheels";
    case ToolResult::stance_off: return "Stance is off this session";
    case ToolResult::car_saved: return "Car saved";
    case ToolResult::cars_full: return "You can keep up to 50 cars";
    case ToolResult::car_ready:
        if (menu.expected)
            return written(buffer, std::snprintf(buffer, size, "Ready, %d of %d parts are on", menu.arrived,
                                                 menu.expected), size);
        return "Ready";
    case ToolResult::car_renamed:
    case ToolResult::location_renamed:
    case ToolResult::outfit_renamed: return "Renamed";
    case ToolResult::car_deleted: return "Car deleted";
    case ToolResult::car_failed: return "Couldn't change the car file";
    case ToolResult::wrong_model: return "Get in the same model first";
    case ToolResult::cant_save: return "This vehicle can't be saved";
    case ToolResult::camera_stopped: return "Camera stopped";
    case ToolResult::noclip_stopped: return "Noclip stopped";
    case ToolResult::hiring: return "Hiring";
    case ToolResult::guard_hired: return "Bodyguard hired";
    case ToolResult::guard_missing: return "They didn't show up";
    case ToolResult::guard_is_police: return "The game sees them as police";
    case ToolResult::guard_unarmed: return "They kept their own weapon";
    case ToolResult::guards_full: return "You can have up to 7 bodyguards";
    case ToolResult::no_guards: return "Hire a bodyguard first";
    case ToolResult::guards_brought: return "Your bodyguards are here";
    case ToolResult::guards_healed: return "Bodyguards healed";
    case ToolResult::guards_gone: return "Bodyguards sent away";
    case ToolResult::camera_refused: return "The game didn't start the camera";
    case ToolResult::no_camera: return "Start the free camera first";
    case ToolResult::changing: return "Changing";
    case ToolResult::still_changing: return "Still changing";
    case ToolResult::some_clothes:
        return written(buffer, std::snprintf(buffer, size, "%d of %d pieces are on", menu.arrived, menu.expected), size);
    case ToolResult::outfit_refused: return "The game didn't take this outfit";
    case ToolResult::outfit_timed_out: return "The clothes didn't load";
    case ToolResult::clothes_back: return "Your old clothes are back";
    case ToolResult::clothes_unreadable: return "Couldn't read your clothes";
    case ToolResult::nothing_worn: return "You're not wearing anything";
    case ToolResult::saved_for_jason: return "Saved for Jason";
    case ToolResult::saved_for_lucia: return "Saved for Lucia";
    case ToolResult::outfit_saved: return "Outfit saved";
    case ToolResult::outfits_full: return "You can keep up to 50 outfits";
    case ToolResult::outfit_deleted: return "Outfit deleted";
    case ToolResult::outfit_failed: return "Couldn't change the outfit file";
    case ToolResult::location_saved: return "Location saved";
    case ToolResult::locations_full: return "You can keep up to 50 locations";
    case ToolResult::location_deleted: return "Location deleted";
    case ToolResult::location_failed: return "Couldn't change the location file";
    case ToolResult::confirm_reveal: return "Can't be undone. Press again.";
    case ToolResult::revealing_map: return "Clearing the fog";
    case ToolResult::map_revealed: return "Map revealed";
    case ToolResult::none: return row.note;
    }
    return {};
}

void tool_note(const Drawing& d, const Menu& menu, const Row& row, float y) noexcept
{
    char buffer[64];
    const auto text = message(menu, row, buffer, sizeof(buffer));
    const bool waiting = menu.result == ToolResult::checking || menu.result == ToolResult::spawning ||
                         menu.result == ToolResult::fetching || menu.result == ToolResult::downloading ||
                         menu.result == ToolResult::fitting || menu.result == ToolResult::reading_paints ||
                         menu.result == ToolResult::revealing_map || menu.result == ToolResult::changing ||
                         menu.result == ToolResult::hiring;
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
