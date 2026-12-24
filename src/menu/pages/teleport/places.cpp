#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Icon kind_icons[] = {
    Icon::gun, Icon::wrench, Icon::house, Icon::shirt, Icon::dumbbell, Icon::ink, Icon::ring, Icon::bank, Icon::fuel,
    Icon::meal, Icon::bag
};
static_assert(std::size(kind_icons) == places::kind_names.size());

static void format_distance(Row& row, float meters, SpeedUnit unit) noexcept
{
    const float feet = meters * 3.28084f;
    if (unit == SpeedUnit::mph && feet < 1000)
        format(row, "%d ft", static_cast<int>(feet / 10) * 10);
    else if (unit == SpeedUnit::mph)
        format(row, "%.1f mi", meters / 1609.344f);
    else if (meters < 1000)
        format(row, "%d m", static_cast<int>(meters / 10) * 10);
    else
        format(row, "%.1f km", meters / 1000);
}

Row place_row(const Menu& menu, std::uint16_t index) noexcept
{
    const auto* place = places::place(index);
    if (!place)
        return {};
    Row row{.label = places::short_name(*place), .icon = kind_icons[static_cast<std::size_t>(place->kind)],
            .tool = Tool::place, .place = index, .note = "Teleports you there. It may be closed."};
    if (menu.here)
        format_distance(row, places::distance(*place, *menu.here), menu.preferences.speedometer.unit);
    return row;
}

PageView places_view(const Menu&) noexcept
{
    return {"Places", 1 + static_cast<int>(places::kind_names.size())};
}

Row places_row(const Menu&, int index) noexcept
{
    if (index == 0)
        return {.label = "Search", .icon = Icon::search, .kind = RowKind::link, .target = {PageKind::place_search},
                .note = "Find a place by name, nearest first."};
    const int kind = index - 1;
    Row row{.label = places::kind_names[kind], .icon = kind_icons[kind], .kind = RowKind::link,
            .target = {PageKind::place_list, static_cast<std::uint8_t>(kind)}};
    format(row, "%d", static_cast<int>(places::of(static_cast<places::Kind>(kind)).size()));
    return row;
}

PageView place_list_view(const Menu&, int kind) noexcept
{
    return {places::kind_names[kind], static_cast<int>(places::of(static_cast<places::Kind>(kind)).size())};
}

Row place_list_row(const Menu& menu, int kind, int index) noexcept
{
    const auto known = places::of(static_cast<places::Kind>(kind));
    const auto& list = menu.place_list;
    if (list.count == known.size() && static_cast<int>(list.kind) == kind)
        return place_row(menu, list.order[static_cast<std::size_t>(index)]);
    return place_row(menu, static_cast<std::uint16_t>(known.data() - places::all().data() + index));
}

PageView place_search_view(const Menu& menu) noexcept
{
    return {"Search", 1 + menu.place_search.count};
}

Row place_search_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return search_field(menu.place_search, "Try pizza or 247");
    return place_row(menu, menu.place_search.results[static_cast<std::size_t>(index - 1)]);
}

}
