#pragma once

#include <cstdint>

namespace veyron {

enum class Tool : std::uint8_t {
    none, repair, wash, clear_wanted, set_time, waypoint, location, undo_teleport,
    heal, set_wanted, add_money, remove_money,
    refill_ammo, set_weather,
    fill_all_ammo, armor, give_weapon, get_loadout, save_loadout, drive,
    set_dirt, set_plate, random_plate, switch_light, play_animation, stop_animation,
    bring_car, to_my_car, everything_off,
    place, clean_record, set_temper,
    fit_part, full_upgrade, back_to_stock, set_paint, original_paint, set_stance,
    free_camera, to_camera, reveal_map, saved_location, noclip,
    hire_guard, bring_guards, heal_guards, dismiss_guards
};

enum class ToolResult : std::uint8_t {
    none, repaired, cleared, time_set, no_vehicle, no_wanted, in_mission,
    no_player, unavailable, incomplete, unconfirmed, checking, heat_unavailable, stars_only, timed_out,
    teleported, no_waypoint, no_ground, no_undo, washed,
    spawning, spawned, model_timeout, spawn_failed, lost_track, spawn_unavailable,
    needs_keyboard, pinned, unpinned, favorites_full,
    healed, wanted_set, wanted_blocked,
    money_changed, money_full, money_empty, money_busy, needs_newer_vise,
    ammo_refilled, no_ammo, weather_set, weather_refused,
    fetching, weapon_ready, weapon_refused, loadout_ready, loadout_partial, loadout_empty, loadout_saved,
    nothing_carried, armor_filled,
    driving, arrived, took_over, drive_stopped, left_seat, not_driving, cars_only, waypoint_gone, stuck,
    plate_changed, performing, animation_stopped, not_performing, on_foot_only,
    plate_set, plate_saved, plate_removed, plate_refused, plate_missed, no_plate, type_plate_first,
    typing_needs_keyboard, needs_known_build, plates_off,
    car_brought, car_replaced, no_last_car, car_gone, car_taken, go_there_instead,
    everything_off, profile_loaded, profile_saved, profile_added, profile_deleted, profile_copied, profile_failed,
    profiles_full, confirm_delete, no_profile_copied, clipboard_busy, folder_opened, folder_failed,
    downloading, update_installed, update_cancelled, update_failed, link_copied,
    record_cleaned, temper_set, story_character_only,
    fitting, still_fitting, part_fitted, part_refused, some_parts, fully_upgraded, no_upgrades, stock_again,
    nothing_changed, reading_paints, paint_refused, paint_restored, paints_unreadable, no_third_color, parts_off,
    needs_four_wheels, stance_lowered, stance_refused, stance_off,
    car_saved, cars_full, car_ready, car_renamed, car_deleted, car_failed, wrong_model, cant_save,
    camera_stopped, camera_refused, no_camera, noclip_stopped,
    changing, still_changing, outfit_on, some_clothes, outfit_refused, outfit_timed_out, clothes_back,
    clothes_unreadable, nothing_worn, saved_for_jason, saved_for_lucia,
    outfit_saved, outfits_full, outfit_renamed, outfit_deleted, outfit_failed,
    location_saved, locations_full, location_renamed, location_deleted, location_failed,
    hiring, guard_hired, guard_missing, guard_is_police, guard_unarmed, guards_full, no_guards, guards_brought,
    guards_healed, guards_gone,
    confirm_reveal, revealing_map, map_revealed
};

}
