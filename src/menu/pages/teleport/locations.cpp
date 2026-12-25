#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

#include <cmath>

namespace veyron::pages {

static constexpr Row location_actions[] = {
    {.label = "Teleport", .icon = Icon::pin, .tool = Tool::saved_location, .note = "Back to this exact spot."},
    {.label = "Move it here", .icon = Icon::save, .note = "Replaces it with where you are now.",
     .location = LocationAction::move_here},
    {.label = "Rename", .icon = Icon::pencil, .kind = RowKind::link, .target = {PageKind::location_name}},
    {.label = "Delete", .icon = Icon::trash, .note = "Deletes the file too.", .location = LocationAction::remove}
};

PageView locations_view(const Menu& menu) noexcept
{
    return {"Saved locations", first_location_row + (menu.locations.count ? menu.locations.count : 1)};
}

Row locations_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return {.label = "Save this spot", .icon = Icon::save, .note = "Where you are and which way you face.",
                .location = LocationAction::save};
    const int number = index - first_location_row;
    const auto* location = menu.locations.at(number);
    if (!location)
        return {.label = "No saved locations yet", .icon = Icon::pin, .kind = RowKind::info,
                .note = "Go somewhere and save it."};
    Row row{.label = location->name(), .icon = Icon::pin, .kind = RowKind::link,
            .target = {PageKind::saved_location, static_cast<std::uint8_t>(number)}};
    if (menu.here)
        format_distance(row, std::hypot(location->spot.x - menu.here->x, location->spot.y - menu.here->y),
                        menu.preferences.speedometer.unit);
    return row;
}

PageView saved_location_view(const Menu& menu, int number) noexcept
{
    const auto* location = menu.locations.at(number);
    return location ? PageView{location->name(), static_cast<int>(std::size(location_actions))}
                    : PageView{"Saved location", 1};
}

Row saved_location_row(const Menu& menu, int number, int index) noexcept
{
    if (!menu.locations.at(number))
        return {.label = "This location is gone", .icon = Icon::blank, .kind = RowKind::info};
    auto row = location_actions[index];
    if (row.kind == RowKind::link)
        row.target.argument = static_cast<std::uint8_t>(number);
    return row;
}

PageView location_name_view(const Menu&) noexcept
{
    return {"Rename", 1};
}

Row location_name_row(const Menu& menu, int) noexcept
{
    const auto name = menu.location_name.query();
    return {.label = name.empty() ? "Type a name" : name, .icon = Icon::pencil, .kind = RowKind::field,
            .note = "Letters, digits, spaces, - and '.", .location = LocationAction::rename};
}

}
