#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView customize_view(const Menu&) noexcept
{
    return {"Customize", 3};
}

static Row dirt_row(const Menu& menu) noexcept
{
    Row row{.label = "Dirt", .icon = Icon::mud, .kind = RowKind::choice, .tool = Tool::set_dirt,
            .note = "Changes on your vehicle right away."};
    if (menu.dirt == unknown_dirt)
        format(row, "-");
    else if (menu.dirt == 0)
        format(row, "Clean");
    else if (menu.dirt == dirtiest)
        format(row, "Filthy");
    else
        format(row, "%d%%", menu.dirt * 100 / dirtiest);
    return row;
}

Row customize_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0:
        return {.label = "Lights & sirens", .icon = Icon::headlight, .kind = RowKind::link,
                .target = {PageKind::lights}, .note = "Headlights, hazards, indicators and siren."};
    case 1:
        return dirt_row(menu);
    default:
        return {.label = "Plate", .icon = Icon::plate, .kind = RowKind::link, .target = {PageKind::plate},
                .note = "Type your own number plate."};
    }
}

}
