#include "preferences.hpp"
#include "file.hpp"
#include "names.hpp"
#include "platform/platform.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"

#include <array>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace veyron {

static bool parse_value(std::string_view text, int minimum, int maximum, std::uint8_t& value)
{
    int number = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    if (result.ec != std::errc{} || result.ptr != end ||
        number < minimum || number > maximum || number % 5 != 0)
        return false;
    value = static_cast<std::uint8_t>(number);
    return true;
}

static bool parse_toggles(std::string_view text, ToggleSet& toggles)
{
    toggles = 0;
    while (!text.empty()) {
        const auto comma = text.find(',');
        const auto name = text.substr(0, comma);
        const auto toggle = bit(find_toggle(name));
        if (name.empty() || ((toggles | session_toggles) & toggle))
            return false;
        toggles |= toggle;
        if (comma == std::string_view::npos)
            break;
        text.remove_prefix(comma + 1);
        if (text.empty())
            return false;
    }
    return true;
}

static std::string toggle_list(ToggleSet toggles)
{
    std::string list;
    for (const auto& [name, toggle] : toggle_names) {
        if (!(toggles & ~session_toggles & bit(toggle)))
            continue;
        if (!list.empty())
            list += ',';
        list += name;
    }
    return list;
}

template <typename Visit>
static void each_name(std::string_view text, Visit&& visit)
{
    while (!text.empty()) {
        const auto comma = text.find(',');
        visit(text.substr(0, comma));
        if (comma == std::string_view::npos)
            break;
        text.remove_prefix(comma + 1);
    }
}

static constexpr std::pair<std::string_view, SpawnOption> option_names[] = {
    {"warp_in", SpawnOption::warp_in},
    {"delete_previous", SpawnOption::delete_previous},
    {"ready", SpawnOption::ready},
    {"remove_tracker", SpawnOption::remove_tracker},
    {"custom_plate", SpawnOption::custom_plate}
};

static std::uint8_t parse_options(std::string_view text)
{
    std::uint8_t options = 0;
    each_name(text, [&](std::string_view name) {
        for (const auto& [known, option] : option_names) {
            if (known == name)
                options |= bit(option);
        }
    });
    return options;
}

static std::string option_list(std::uint8_t options)
{
    std::string list;
    for (const auto& [name, option] : option_names) {
        if (!(options & bit(option)))
            continue;
        if (!list.empty())
            list += ',';
        list += name;
    }
    return list;
}

template <typename List>
static List parse_vehicles(std::string_view text)
{
    List list;
    each_name(text, [&](std::string_view model) { list.add(catalog::find_model(model)); });
    return list;
}

template <typename List>
static std::string vehicle_list(const List& list)
{
    std::string text;
    for (std::size_t i = 0; i < list.count; ++i) {
        if (const auto* vehicle = catalog::vehicle(list[i])) {
            if (!text.empty())
                text += ',';
            text += vehicle->model;
        }
    }
    return text;
}

static std::string skipped_version(update::Version version)
{
    if (version.empty())
        return {};
    char buffer[24];
    const int length = update::format_version(version, buffer, sizeof(buffer));
    return length > 0 ? std::string(buffer, static_cast<std::size_t>(length)) : std::string{};
}

static bool parse_switch(std::string_view text, bool& value)
{
    if (text != "0" && text != "1")
        return false;
    value = text == "1";
    return true;
}

static void parse_loadout(std::string_view text, Loadout& loadout)
{
    each_name(text, [&](std::string_view entry) {
        std::uint32_t weapon = 0;
        const auto end = entry.data() + entry.size();
        const auto result = std::from_chars(entry.data(), end, weapon, 16);
        if (result.ec == std::errc{} && result.ptr == end)
            loadout.add(weapon);
    });
}

static std::string weapon_list(const Loadout& loadout)
{
    std::string text;
    for (const auto weapon : loadout) {
        char hash[9];
        std::snprintf(hash, sizeof(hash), "%08X", weapon);
        if (!text.empty())
            text += ',';
        text += hash;
    }
    return text;
}

static std::size_t loadout_slot(std::string_view entry) noexcept
{
    if (!entry.starts_with("loadout") || entry.size() < 9 || entry[8] != '=')
        return own_loadouts;
    const auto slot = static_cast<std::size_t>(entry[7] - '1');
    return std::min(slot, own_loadouts);
}

static Preferences first_run() noexcept
{
    Preferences preferences;
    preferences.speedometer.unit = uses_miles() ? SpeedUnit::mph : SpeedUnit::kmh;
    return preferences;
}

Preferences load_preferences(SettingsReport* report) noexcept
{
    try {
        const auto path = settings_path();
        std::error_code error;
        if (report)
            report->missing = !path.empty() && !std::filesystem::exists(path, error) && !error;
        std::ifstream file(path);
        std::string line;
        Preferences result = first_run();
        bool scale = false;
        bool opacity = false;
        bool menu_key = false;
        bool remember = false;
        bool toggles = false;
        bool speed = false;
        bool damage = false;
        bool ammo = false;
        bool wind = false;
        bool traffic = false;
        bool people = false;
        bool power = false;
        bool top_speed = false;
        bool drive_style = false;
        bool drive_speed = false;
        std::array<bool, own_loadouts + 1> loadouts{};
        loadouts[own_loadouts] = true;
        bool plate = false;
        bool options = false;
        bool favorites = false;
        bool recent = false;
        bool photos = false;
        bool updates = false;
        bool skipped = false;
        bool speedometer = false;
        bool unit = false;
        bool dash = false;
        bool camera_speed = false;
        bool camera_fov = false;
        bool noclip_speed = false;
        bool guard_kind = false;
        bool guard_weapon = false;
        bool guard_god_mode = false;
        if (!std::getline(file, line) || line != "[Veyron]")
            return first_run();
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            const std::string_view entry(line);
            if (entry.starts_with("scale=") && !scale)
                scale = parse_value(entry.substr(6), 80, 125, result.scale);
            else if (entry.starts_with("opacity=") && !opacity)
                opacity = parse_value(entry.substr(8), 60, 100, result.opacity);
            else if (entry.starts_with("menu_key=") && !menu_key) {
                const auto key = find_menu_key(entry.substr(9));
                result.menu_key = key.value_or(default_menu_key);
                if (report)
                    report->unknown_menu_key = !key;
                menu_key = true;
            } else if (entry.starts_with("remember_toggles=") && !remember && parse_switch(entry.substr(17), result.remember_toggles))
                remember = true;
            else if (entry.starts_with("toggles=") && !toggles && parse_toggles(entry.substr(8), result.toggles))
                toggles = true;
            else if (entry.starts_with("run_speed=") && !speed) {
                read_run_speed(entry.substr(10), result.run_speed);
                speed = true;
            } else if (entry.starts_with("damage=") && !damage) {
                read_level(entry.substr(7), damage_levels, result.weapons.damage);
                damage = true;
            } else if (entry.starts_with("special_ammo=") && !ammo) {
                read_ammo(entry.substr(13), result.weapons.ammo);
                ammo = true;
            } else if (entry.starts_with("wind=") && !wind) {
                read_level(entry.substr(5), wind_levels, result.world.wind);
                wind = true;
            } else if (entry.starts_with("traffic=") && !traffic) {
                read_level(entry.substr(8), density_levels, result.world.traffic);
                traffic = true;
            } else if (entry.starts_with("people=") && !people) {
                read_level(entry.substr(7), density_levels, result.world.people);
                people = true;
            } else if (entry.starts_with("engine_power=") && !power) {
                read_level(entry.substr(13), power_levels, result.tuning.power);
                power = true;
            } else if (entry.starts_with("top_speed=") && !top_speed) {
                read_level(entry.substr(10), top_speed_levels, result.tuning.top_speed);
                top_speed = true;
            } else if (entry.starts_with("drive_style=") && !drive_style) {
                result.drive.style = find_style(entry.substr(12));
                drive_style = true;
            } else if (entry.starts_with("drive_speed=") && !drive_speed) {
                read_level(entry.substr(12), drive_speeds, result.drive.speed);
                drive_speed = true;
            } else if (const auto slot = loadout_slot(entry); !loadouts[slot]) {
                parse_loadout(entry.substr(9), result.loadouts[slot]);
                loadouts[slot] = true;
            } else if (entry.starts_with("plate=") && !plate) {
                result.plate = clean_plate(entry.substr(6));
                plate = true;
            } else if (entry.starts_with("spawn_options=") && !options) {
                result.spawn_options = parse_options(entry.substr(14));
                options = true;
            } else if (entry.starts_with("favorites=") && !favorites) {
                result.favorites = parse_vehicles<Favorites>(entry.substr(10));
                favorites = true;
            } else if (entry.starts_with("recent=") && !recent) {
                result.recent = parse_vehicles<Recent>(entry.substr(7));
                recent = true;
            } else if (entry.starts_with("photos=") && !photos) {
                parse_switch(entry.substr(7), result.photos);
                photos = true;
            } else if (entry.starts_with("updates=") && !updates) {
                parse_switch(entry.substr(8), result.updates);
                updates = true;
            } else if (entry.starts_with("skip_update=") && !skipped) {
                if (const auto version = update::parse_version(entry.substr(12)))
                    result.skip_update = *version;
                skipped = true;
            } else if (entry.starts_with("speedometer=") && !speedometer) {
                parse_switch(entry.substr(12), result.speedometer.shown);
                speedometer = true;
            } else if (entry.starts_with("speed_unit=") && !unit) {
                read_unit(entry.substr(11), result.speedometer.unit);
                unit = true;
            } else if (entry.starts_with("speedometer_position=") && !dash) {
                read_dash(entry.substr(21), result.speedometer.spot);
                dash = true;
            } else if (entry.starts_with("camera_speed=") && !camera_speed) {
                read_camera_speed(entry.substr(13), result.camera.speed);
                camera_speed = true;
            } else if (entry.starts_with("camera_fov=") && !camera_fov) {
                parse_value(entry.substr(11), narrowest_fov, widest_fov, result.camera.fov);
                camera_fov = true;
            } else if (entry.starts_with("noclip_speed=") && !noclip_speed) {
                read_camera_speed(entry.substr(13), result.noclip_speed);
                noclip_speed = true;
            } else if (entry.starts_with("bodyguard_kind=") && !guard_kind) {
                read_guard_kind(entry.substr(15), result.guards.kind);
                guard_kind = true;
            } else if (entry.starts_with("bodyguard_weapon=") && !guard_weapon) {
                read_guard_weapon(entry.substr(17), result.guards.weapon);
                guard_weapon = true;
            } else if (entry.starts_with("bodyguard_god_mode=") && !guard_god_mode) {
                result.guards.god_mode = entry.substr(19) == "1";
                guard_god_mode = true;
            } else if (!entry.empty()) {
                return first_run();
            }
        }
        if (file.eof() && !file.bad() && scale && opacity) {
            if (result.plate.empty())
                result.spawn_options &= static_cast<std::uint8_t>(~bit(SpawnOption::custom_plate));
            if (!result.remember_toggles) {
                result.toggles = 0;
                result.run_speed = run_speed::normal;
                result.weapons = {};
                result.world = {};
                result.tuning = {};
            }
            return result;
        }
    } catch (...) {
        return first_run();
    }
    return first_run();
}

bool save_preferences(const Preferences& preferences) noexcept
{
    try {
        const auto path = settings_path();
        if (path.empty())
            return false;
        const auto saved = toggle_list(preferences.remember_toggles ? preferences.toggles : ToggleSet{0});
        const int speed = preferences.remember_toggles ? preferences.run_speed : run_speed::normal;
        const auto weapons = preferences.remember_toggles ? preferences.weapons : WeaponOptions{};
        const auto world = preferences.remember_toggles ? preferences.world : WorldOptions{};
        const auto tuning = preferences.remember_toggles ? preferences.tuning : TuningOptions{};
        std::string loadouts;
        for (std::size_t i = 0; i < own_loadouts; ++i)
            loadouts += "\r\nloadout" + std::to_string(i + 1) + "=" + weapon_list(preferences.loadouts[i]);
        const std::string text = "[Veyron]\r\nscale=" + std::to_string(preferences.scale) +
                                 "\r\nopacity=" + std::to_string(preferences.opacity) +
                                 "\r\nmenu_key=" + std::string(menu_key_name(preferences.menu_key)) +
                                 "\r\nremember_toggles=" + (preferences.remember_toggles ? "1" : "0") +
                                 "\r\ntoggles=" + saved +
                                 "\r\nrun_speed=" + std::to_string(speed) +
                                 "\r\ndamage=" + std::to_string(weapons.damage) +
                                 "\r\nspecial_ammo=" + std::string(ammo_name(weapons.ammo)) +
                                 "\r\nwind=" + std::to_string(world.wind) +
                                 "\r\ntraffic=" + std::to_string(world.traffic) +
                                 "\r\npeople=" + std::to_string(world.people) +
                                 "\r\nengine_power=" + std::to_string(tuning.power) +
                                 "\r\ntop_speed=" + std::to_string(tuning.top_speed) +
                                 "\r\ndrive_style=" + std::string(style_name(preferences.drive.style)) +
                                 "\r\ndrive_speed=" + std::to_string(preferences.drive.speed) + loadouts +
                                 "\r\nplate=" + std::string(preferences.plate.view()) +
                                 "\r\nspawn_options=" + option_list(preferences.spawn_options) +
                                 "\r\nfavorites=" + vehicle_list(preferences.favorites) +
                                 "\r\nrecent=" + vehicle_list(preferences.recent) +
                                 "\r\nphotos=" + (preferences.photos ? "1" : "0") +
                                 "\r\nupdates=" + (preferences.updates ? "1" : "0") +
                                 "\r\nskip_update=" + skipped_version(preferences.skip_update) +
                                 "\r\nspeedometer=" + (preferences.speedometer.shown ? "1" : "0") +
                                 "\r\nspeed_unit=" + std::string(unit_name(preferences.speedometer.unit)) +
                                 "\r\nspeedometer_position=" + std::string(dash_name(preferences.speedometer.spot)) +
                                 "\r\ncamera_speed=" + std::string(camera_speed_name(preferences.camera.speed)) +
                                 "\r\ncamera_fov=" + std::to_string(preferences.camera.fov) +
                                 "\r\nnoclip_speed=" + std::string(camera_speed_name(preferences.noclip_speed)) +
                                 "\r\nbodyguard_kind=" + std::string(guard_kind_name(preferences.guards.kind)) +
                                 "\r\nbodyguard_weapon=" + std::string(guard_weapon_name(preferences.guards.weapon)) +
                                 "\r\nbodyguard_god_mode=" + (preferences.guards.god_mode ? "1" : "0") + "\r\n";
        return write_file(path, text, Existing::replace);
    } catch (...) {
        return false;
    }
}

}
