#pragma once

#include "page.hpp"
#include "gameplay/result.hpp"
#include "gameplay/toggle.hpp"
#include "gameplay/travel/places/catalog/places.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"
#include "gameplay/vehicle/customize/lights.hpp"
#include "gameplay/vehicle/customize/stance/stance.hpp"
#include "gameplay/vehicle/spawn/options.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

enum class Icon : std::uint8_t {
    person, car, globe, sliders, pad, exit, star, clock, scale, opacity, reset, shield, bolt, pin, flip, save,
    search, drop, trash, key, photo, download, skip,
    heart, hidden, speed, jump, focus, siren, cash, plus, minus,
    gun, bullet, flame, cloud, snowflake, pause, wind,
    wrench, hourglass, tiles,
    gauge, wheel, drift, crate, knife, rocket, grenade, vest,
    brush, bottle, tire, fuel, headlight, beam, hazard, turn_left, turn_right, muted, plate, mud, pencil, shuffle,
    music, stop, seat, lean, bed, cup, phone, dumbbell, broom, folder, copy, play,
    house, shirt, ink, ring, bank, meal, bag, map, record, mask, unseen,
    spray, palette, engine, stance, height, camber, track, seats, sticker, camera, blank
};

enum class RowKind : std::uint8_t { link, action, toggle, choice, car, field, binding, info, close };
enum class Setting : std::uint8_t {
    none, scale, opacity, remember, photos, updates, reset, run_speed, account, amount,
    damage, special_ammo, wind, slow_motion, traffic, people,
    engine_power, top_speed, drive_style, drive_speed, loadout,
    speedometer, speed_unit, dash_spot, mix_layer, camera_speed, camera_fov, freeze_world, noclip_speed,
    guard_weapon, guard_god_mode
};
enum class ProfileAction : std::uint8_t {
    none, refresh, load, save_new, add_copied, open_folder, overwrite, show_file, copy_text, remove
};
enum class UpdateChoice : std::uint8_t { none, install, copy_link, later, skip };
enum class GarageAction : std::uint8_t { none, refresh, park, spawn, put_on, replace, rename, remove };
enum class OutfitAction : std::uint8_t { none, refresh, save, wear, undo, replace, rename, remove };
enum class LocationAction : std::uint8_t { none, refresh, save, move_here, rename, remove };
enum class PaintControl : std::uint8_t { none, primary, secondary, third, red, green, blue };

struct Row {
    std::string_view label;
    std::uint16_t number = 0;
    Icon icon = Icon::car;
    RowKind kind = RowKind::action;
    PageId target{};
    Tool tool = Tool::none;
    Toggle toggle = Toggle::none;
    Setting setting = Setting::none;
    SpawnOption option = SpawnOption::none;
    std::uint16_t vehicle = catalog::no_vehicle;
    std::uint16_t place = places::nowhere;
    std::uint32_t weapon = 0;
    std::uint32_t animation = 0;
    Light light = Light::headlights;
    std::uint8_t slot = 0;
    std::uint32_t part = 0;
    PaintControl paint = PaintControl::none;
    StancePart stance = StancePart::none;
    std::string_view note;
    std::string_view detail;
    std::array<char, 24> value{};
    bool on = false;
    bool pinned = false;
    std::uint8_t binding = 0;
    UpdateChoice update = UpdateChoice::none;
    ProfileAction profile = ProfileAction::none;
    GarageAction garage = GarageAction::none;
    OutfitAction outfit = OutfitAction::none;
    LocationAction location = LocationAction::none;

    std::string_view shown_value() const noexcept { return value.data(); }
};

}
