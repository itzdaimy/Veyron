#pragma once

#include "preferences.hpp"

namespace veyron {

struct Setup {
    ToggleSet toggles = 0;
    std::uint16_t run_speed = run_speed::normal;
    WeaponOptions weapons;
    WorldOptions world;
    TuningOptions tuning;
    DriveOptions drive;

    bool operator==(const Setup&) const = default;
};

inline Setup setup_of(const Preferences& preferences) noexcept
{
    return {preferences.toggles, preferences.run_speed, preferences.weapons,
            preferences.world, preferences.tuning, preferences.drive};
}

inline void apply(Preferences& preferences, const Setup& setup) noexcept
{
    preferences.toggles = setup.toggles;
    preferences.run_speed = setup.run_speed;
    preferences.weapons = setup.weapons;
    preferences.world = setup.world;
    preferences.tuning = setup.tuning;
    preferences.drive = setup.drive;
}

}
