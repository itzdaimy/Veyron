#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView movement_view(const Menu&) noexcept
{
    return {"Movement", 3};
}

Row movement_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0: {
        Row row{.label = "Run speed", .icon = Icon::speed, .kind = RowKind::choice, .setting = Setting::run_speed,
                .note = "How fast you run on foot."};
        format(row, "%d.%02dx", menu.preferences.run_speed / 100, menu.preferences.run_speed % 100);
        return row;
    }
    case 1:
        return toggle_row(menu, {.label = "Super jump", .icon = Icon::jump, .kind = RowKind::toggle,
                                 .toggle = Toggle::super_jump, .note = "Jump way higher and land safely."});
    default:
        return toggle_row(menu, {.label = "No ragdoll", .icon = Icon::person, .kind = RowKind::toggle,
                                 .toggle = Toggle::no_ragdoll, .note = "Stay on your feet when you get hit."});
    }
}

}
