#include "profile.hpp"
#include "json/json.hpp"
#include "settings/names.hpp"

namespace veyron {

static bool allowed(char letter) noexcept
{
    return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') ||
           letter == ' ' || letter == '-' || letter == '\'';
}

std::string clean_name(std::string_view text)
{
    std::string name;
    for (const char letter : text) {
        if (name.size() == longest_profile_name)
            break;
        const bool repeated_space = letter == ' ' && (name.empty() || name.back() == ' ');
        if (allowed(letter) && !repeated_space)
            name += letter;
    }
    while (!name.empty() && name.back() == ' ')
        name.pop_back();
    return name;
}

static std::string_view number(const Json& root, std::string_view key) noexcept
{
    const auto* value = root.get(key);
    return value && value->is(Json::Kind::number) ? std::string_view(value->text) : std::string_view{};
}

static ToggleSet read_toggles(const Json& root) noexcept
{
    ToggleSet toggles = 0;
    const auto* list = root.get("toggles");
    if (!list || !list->is(Json::Kind::array))
        return toggles;
    for (const auto& item : list->items) {
        if (item.is(Json::Kind::string))
            toggles |= bit(find_toggle(item.text));
    }
    return toggles;
}

std::optional<Profile> read_profile(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);
    if (text.size() > largest_profile)
        return std::nullopt;
    const auto root = parse_json(text);
    if (!root || !root->is(Json::Kind::object) || number(*root, "veyron_profile").empty())
        return std::nullopt;

    Profile profile;
    profile.rename(clean_name(root->string("name")));
    auto& setup = profile.setup;
    setup.toggles = read_toggles(*root);
    read_run_speed(number(*root, "run_speed"), setup.run_speed);
    read_level(number(*root, "damage"), damage_levels, setup.weapons.damage);
    read_ammo(root->string("special_ammo"), setup.weapons.ammo);
    read_level(number(*root, "wind"), wind_levels, setup.world.wind);
    read_level(number(*root, "slow_motion"), speed_levels, setup.world.speed);
    read_level(number(*root, "traffic"), density_levels, setup.world.traffic);
    read_level(number(*root, "people"), density_levels, setup.world.people);
    read_level(number(*root, "engine_power"), power_levels, setup.tuning.power);
    read_level(number(*root, "top_speed"), top_speed_levels, setup.tuning.top_speed);
    setup.drive.style = find_style(root->string("drive_style"));
    read_level(number(*root, "drive_speed"), drive_speeds, setup.drive.speed);
    return profile;
}

std::string write_profile(const Profile& profile)
{
    const auto& setup = profile.setup;
    std::string toggles;
    for (const auto& [name, toggle] : toggle_names) {
        if (!(setup.toggles & bit(toggle)))
            continue;
        if (!toggles.empty())
            toggles += ", ";
        toggles += '"' + std::string(name) + '"';
    }

    std::string text = "{\n  \"veyron_profile\": 1";
    const auto add = [&](std::string_view key, const std::string& value) {
        text += ",\n  \"" + std::string(key) + "\": " + value;
    };
    const auto quoted = [](std::string_view value) { return '"' + std::string(value) + '"'; };
    add("name", quoted(profile.name()));
    add("toggles", '[' + toggles + ']');
    add("run_speed", std::to_string(setup.run_speed));
    add("damage", std::to_string(setup.weapons.damage));
    add("special_ammo", quoted(ammo_name(setup.weapons.ammo)));
    add("wind", std::to_string(setup.world.wind));
    add("slow_motion", std::to_string(setup.world.speed));
    add("traffic", std::to_string(setup.world.traffic));
    add("people", std::to_string(setup.world.people));
    add("engine_power", std::to_string(setup.tuning.power));
    add("top_speed", std::to_string(setup.tuning.top_speed));
    add("drive_style", quoted(style_name(setup.drive.style)));
    add("drive_speed", std::to_string(setup.drive.speed));
    return text + "\n}\n";
}

}
