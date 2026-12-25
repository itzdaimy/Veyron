#pragma once

#include <cstdint>

namespace veyron {

enum class PageKind : std::uint8_t {
    home, menu_search, player, movement, abilities, police, money, animations, animation_list, animation_search,
    outfits, saved_outfit, outfit_name, bodyguards,
    vehicle, garage, saved_car, car_name, customize, paint, mix, parts, part_group, part_slot, stance,
    lights, plate, plate_text, performance, autopilot, speedometer,
    spawn, search, favorites, recent, classes, class_cars, spawn_options,
    weapons, loadouts, weapon_kinds, weapon_list, gear, teleport, places, place_list, place_search,
    locations, saved_location, location_name, world, camera,
    profiles, profile, profile_name, settings, controls, update
};

struct PageId {
    PageKind kind = PageKind::home;
    std::uint8_t argument = 0;

    bool operator==(const PageId&) const = default;
};

}
