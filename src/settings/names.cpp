#include "names.hpp"
#include "gameplay/player/movement/run_speed.hpp"

namespace veyron {

static constexpr std::pair<std::string_view, SpecialAmmo> ammo_names[] = {
    {"off", SpecialAmmo::off},
    {"explosive", SpecialAmmo::explosive},
    {"fire", SpecialAmmo::fire}
};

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
    for (const auto& [name, known] : ammo_names) {
        if (known == ammo)
            return name;
    }
    return "off";
}

void read_ammo(std::string_view text, SpecialAmmo& ammo) noexcept
{
    for (const auto& [name, known] : ammo_names) {
        if (name == text)
            ammo = known;
    }
}

std::string_view style_name(DriveStyle style) noexcept
{
    return style == DriveStyle::fast ? "fast" : "calm";
}

DriveStyle find_style(std::string_view name) noexcept
{
    return name == "fast" ? DriveStyle::fast : DriveStyle::calm;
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
