#pragma once

#include "game/plate/text.hpp"
#include "gameplay/camera/options.hpp"
#include "gameplay/player/bodyguards/options.hpp"
#include "gameplay/player/movement/run_speed.hpp"
#include "gameplay/toggle.hpp"
#include "gameplay/vehicle/autopilot/options.hpp"
#include "gameplay/vehicle/garage/garage.hpp"
#include "gameplay/vehicle/spawn/options.hpp"
#include "gameplay/vehicle/speed/options.hpp"
#include "gameplay/vehicle/tuning/options.hpp"
#include "gameplay/weapons/loadout/loadout.hpp"
#include "gameplay/weapons/options.hpp"
#include "gameplay/world/options.hpp"
#include "input/menu_key.hpp"
#include "update/version.hpp"

#include <cstdint>

namespace veyron {

struct Preferences {
    std::uint8_t scale = 100;
    std::uint8_t opacity = 95;
    std::uint8_t menu_key = default_menu_key;
    bool remember_toggles = true;
    bool photos = true;
    bool updates = true;
    SpeedometerOptions speedometer;
    CameraOptions camera;
    update::Version skip_update{};
    ToggleSet toggles = 0;
    std::uint16_t run_speed = run_speed::normal;
    CameraSpeed noclip_speed = CameraSpeed::normal;
    GuardOptions guards;
    WeaponOptions weapons;
    WorldOptions world;
    TuningOptions tuning;
    DriveOptions drive;
    Loadouts loadouts{};
    PlateText plate;
    std::uint8_t spawn_options = default_spawn_options;
    Favorites favorites;
    Recent recent;

    bool operator==(const Preferences&) const = default;
    bool has(SpawnOption option) const noexcept { return (spawn_options & bit(option)) != 0; }
};

struct SettingsReport {
    bool missing = false;
    bool unknown_menu_key = false;
};

Preferences load_preferences(SettingsReport* report = nullptr) noexcept;
bool save_preferences(const Preferences& preferences) noexcept;

}
