#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView movement_view(const Menu&) noexcept
{
    return {"Movement", 5};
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
    case 2:
        return toggle_row(menu, {.label = "No ragdoll", .icon = Icon::person, .kind = RowKind::toggle,
                                 .toggle = Toggle::no_ragdoll, .note = "Stay on your feet when you get hit."});
    case 3:
        if (menu.flying)
            return {.label = "Stop noclip", .icon = Icon::stop, .tool = Tool::noclip,
                    .note = "Or close the menu to keep flying."};
        return {.label = "Start noclip", .icon = Icon::play, .tool = Tool::noclip,
                .note = "Fly through anything, also in a car."};
    default: {
        Row row{.label = "Noclip speed", .icon = Icon::wind, .kind = RowKind::choice, .setting = Setting::noclip_speed,
                .note = "Hold Shift or L3 to go faster."};
        format(row, "%s", name_of(menu.preferences.noclip_speed).data());
        return row;
    }
    }
}

}
