#pragma once

#include "page.hpp"
#include "gameplay/result.hpp"
#include "gameplay/toggle.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"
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
    wrench, hourglass, tiles, blank
};

enum class RowKind : std::uint8_t { link, action, toggle, choice, car, field, binding, info, close };
enum class Setting : std::uint8_t {
    none, scale, opacity, remember, photos, updates, reset, run_speed, account, amount,
    damage, special_ammo, wind, slow_motion, traffic, people
};
enum class UpdateChoice : std::uint8_t { none, install, later, skip };

struct Row {
    std::string_view label;
    Icon icon = Icon::car;
    RowKind kind = RowKind::action;
    PageId target{};
    Tool tool = Tool::none;
    Toggle toggle = Toggle::none;
    Setting setting = Setting::none;
    SpawnOption option = SpawnOption::none;
    std::uint16_t vehicle = catalog::no_vehicle;
    std::string_view note;
    std::string_view detail;
    std::array<char, 16> value{};
    bool on = false;
    bool pinned = false;
    std::uint8_t binding = 0;
    UpdateChoice update = UpdateChoice::none;

    std::string_view shown_value() const noexcept { return value.data(); }
};

}
