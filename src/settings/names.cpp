#include "names.hpp"
#include "gameplay/player/movement/run_speed.hpp"

namespace veyron {

static constexpr std::pair<std::string_view, SpecialAmmo> ammo_names[] = {
    {"off", SpecialAmmo::off},
    {"explosive", SpecialAmmo::explosive},
    {"fire", SpecialAmmo::fire}
};

static constexpr std::pair<std::string_view, SpeedUnit> unit_keys[] = {
    {"kmh", SpeedUnit::kmh},
    {"mph", SpeedUnit::mph}
};

static constexpr std::pair<std::string_view, DashSpot> dash_keys[] = {
    {"bottom_right", DashSpot::bottom_right},
    {"bottom_middle", DashSpot::bottom_middle},
    {"top_right", DashSpot::top_right}
};

static constexpr std::pair<std::string_view, CameraSpeed> camera_speed_keys[] = {
    {"normal", CameraSpeed::normal},
    {"slow", CameraSpeed::slow},
    {"fast", CameraSpeed::fast},
    {"very_fast", CameraSpeed::very_fast}
};

static constexpr std::pair<std::string_view, GuardKind> guard_kind_keys[] = {
    {"private_security", GuardKind::private_security},
    {"female_security", GuardKind::female_security},
    {"penthouse_security", GuardKind::penthouse_security},
    {"bouncers", GuardKind::bouncer},
    {"guardia", GuardKind::guardia},
    {"coast_guard", GuardKind::coast_guard},
    {"hitman", GuardKind::hitman},
    {"valentinas_bodyguard", GuardKind::valentinas}
};

static constexpr std::pair<std::string_view, GuardWeapon> guard_weapon_keys[] = {
    {"own", GuardWeapon::own},
    {"pistol", GuardWeapon::pistol},
    {"smg", GuardWeapon::smg},
    {"rifle", GuardWeapon::rifle},
    {"shotgun", GuardWeapon::shotgun}
};

template <typename Value, std::size_t Size>
static std::string_view key_of(const std::pair<std::string_view, Value> (&keys)[Size], Value value) noexcept
{
    for (const auto& [name, known] : keys) {
        if (known == value)
            return name;
    }
    return keys[0].first;
}

template <typename Value, std::size_t Size>
static void read_key(std::string_view text, const std::pair<std::string_view, Value> (&keys)[Size],
                     Value& value) noexcept
{
    for (const auto& [name, known] : keys) {
        if (name == text)
            value = known;
    }
}

Toggle find_toggle(std::string_view name) noexcept
{
    for (const auto& [known, toggle] : toggle_names) {
        if (known == name)
            return toggle;
    }
    return Toggle::none;
}

std::string_view ammo_name(SpecialAmmo ammo) noexcept
{
    return key_of(ammo_names, ammo);
}

void read_ammo(std::string_view text, SpecialAmmo& ammo) noexcept
{
    read_key(text, ammo_names, ammo);
}

std::string_view style_name(DriveStyle style) noexcept
{
    return style == DriveStyle::fast ? "fast" : "calm";
}

DriveStyle find_style(std::string_view name) noexcept
{
    return name == "fast" ? DriveStyle::fast : DriveStyle::calm;
}

std::string_view unit_name(SpeedUnit unit) noexcept
{
    return key_of(unit_keys, unit);
}

void read_unit(std::string_view text, SpeedUnit& unit) noexcept
{
    read_key(text, unit_keys, unit);
}

std::string_view dash_name(DashSpot spot) noexcept
{
    return key_of(dash_keys, spot);
}

void read_dash(std::string_view text, DashSpot& spot) noexcept
{
    read_key(text, dash_keys, spot);
}

std::string_view camera_speed_name(CameraSpeed speed) noexcept
{
    return key_of(camera_speed_keys, speed);
}

void read_camera_speed(std::string_view text, CameraSpeed& speed) noexcept
{
    read_key(text, camera_speed_keys, speed);
}

std::string_view guard_kind_name(GuardKind kind) noexcept
{
    return key_of(guard_kind_keys, kind);
}

void read_guard_kind(std::string_view text, GuardKind& kind) noexcept
{
    read_key(text, guard_kind_keys, kind);
}

std::string_view guard_weapon_name(GuardWeapon weapon) noexcept
{
    return key_of(guard_weapon_keys, weapon);
}

void read_guard_weapon(std::string_view text, GuardWeapon& weapon) noexcept
{
    read_key(text, guard_weapon_keys, weapon);
}

void read_run_speed(std::string_view text, std::uint16_t& speed) noexcept
{
    int percent = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, percent);
    if (result.ec == std::errc{} && result.ptr == end && run_speed::valid(percent))
        speed = static_cast<std::uint16_t>(percent);
}

}
