#pragma once

#include <cstdint>

namespace veyron {

enum class PageKind : std::uint8_t {
    home, menu_search, player, movement, abilities, police, money, animations, animation_list, animation_search,
    vehicle, customize, lights, plate, plate_text, performance, autopilot,
    spawn, search, favorites, recent, classes, class_cars, spawn_options,
    weapons, loadouts, weapon_kinds, weapon_list, gear, teleport, world,
    profiles, profile, profile_name, settings, controls, update
};

struct PageId {
    PageKind kind = PageKind::home;
    std::uint8_t argument = 0;

    bool operator==(const PageId&) const = default;
};

}
