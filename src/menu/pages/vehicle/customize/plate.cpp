#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView plate_view(const Menu&) noexcept
{
    return {"Plate", 3};
}

static Row type_row(const Menu& menu) noexcept
{
    const auto saved = menu.preferences.plate.view();
    if (menu.prompts != Prompts::keyboard && !saved.empty())
        return {.label = "Type plate", .icon = Icon::pencil, .tool = Tool::set_plate,
                .note = "Puts your saved plate on your vehicle.", .detail = saved};
    return {.label = "Type plate", .icon = Icon::pencil, .kind = RowKind::link, .target = {PageKind::plate_text},
            .note = "Up to 8 letters, digits and spaces.", .detail = saved};
}

Row plate_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0:
        return type_row(menu);
    case 1:
        return {.label = "Use on spawned cars", .icon = Icon::car, .kind = RowKind::toggle,
                .option = SpawnOption::custom_plate, .note = "Every car you spawn gets your plate.",
                .on = menu.preferences.has(SpawnOption::custom_plate)};
    default:
        return {.label = "Random plate", .icon = Icon::shuffle, .tool = Tool::random_plate,
                .note = "Gives your vehicle a new number plate."};
    }
}

PageView plate_text_view(const Menu&) noexcept
{
    return {"Type plate", 1};
}

Row plate_text_row(const Menu& menu, int) noexcept
{
    const auto text = menu.plate_input.query();
    Row row{.label = text.empty() ? "Type a plate" : text, .icon = Icon::plate, .kind = RowKind::field,
            .tool = Tool::set_plate,
            .note = text.empty() ? "Leave it empty to remove your plate." : "Saves it and puts it on your vehicle."};
    format(row, "%d of %d", static_cast<int>(text.size()), static_cast<int>(PlateText::longest));
    return row;
}

}
