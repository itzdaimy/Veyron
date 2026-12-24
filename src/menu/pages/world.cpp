#include "pages.hpp"
#include "menu/menu.hpp"
#include "gameplay/world/weather.hpp"

namespace veyron::pages {

static constexpr Row world_rows[] = {
    {.label = "Time of day", .icon = Icon::clock, .kind = RowKind::choice, .tool = Tool::set_time,
     .note = "Use Left or Right to choose the hour."},
    {.label = "Freeze time", .icon = Icon::pause, .kind = RowKind::toggle, .toggle = Toggle::freeze_time,
     .note = "Stops the clock. Pauses in missions."},
    {.label = "Weather", .icon = Icon::cloud, .kind = RowKind::choice, .tool = Tool::set_weather,
     .note = "Use Left or Right, then select to set it."},
    {.label = "Freeze weather", .icon = Icon::snowflake, .kind = RowKind::toggle, .toggle = Toggle::freeze_weather,
     .note = "Keeps this weather. Pauses in missions."},
    {.label = "Wind", .icon = Icon::wind, .kind = RowKind::choice, .setting = Setting::wind,
     .note = "Makes it windier. Pauses in missions."},
    {.label = "Slow motion", .icon = Icon::hourglass, .kind = RowKind::choice, .setting = Setting::slow_motion,
     .note = "Game speed. Pauses in missions."},
    {.label = "Traffic", .icon = Icon::car, .kind = RowKind::choice, .setting = Setting::traffic,
     .note = "Changes gradually. Pauses in missions."},
    {.label = "People", .icon = Icon::person, .kind = RowKind::choice, .setting = Setting::people,
     .note = "Changes gradually. Pauses in missions."},
    {.label = "Reveal map", .icon = Icon::map, .tool = Tool::reveal_map,
     .note = "Clears the fog for good, also in your save."}
};

PageView world_view(const Menu&) noexcept
{
    return {"World", static_cast<int>(std::size(world_rows))};
}

static void format_density(Row& row, int percent) noexcept
{
    if (percent == 100)
        format(row, "Normal");
    else
        format(row, "%gx", percent / 100.);
}

Row world_row(const Menu& menu, int index) noexcept
{
    auto row = toggle_row(menu, world_rows[index]);
    const auto& world = menu.preferences.world;
    if (row.tool == Tool::set_time)
        format(row, "%02d:00", menu.hour);
    else if (row.tool == Tool::set_weather)
        format(row, "%s", weathers[menu.weather].name.data());
    switch (row.setting) {
    case Setting::wind:
        format(row, world.wind ? "%d" : "Normal", world.wind);
        break;
    case Setting::slow_motion:
        format(row, world.speed == 100 ? "Off" : "%d%%", world.speed);
        break;
    case Setting::traffic:
        format_density(row, world.traffic);
        break;
    case Setting::people:
        format_density(row, world.people);
        break;
    default:
        break;
    }
    return row;
}

}
