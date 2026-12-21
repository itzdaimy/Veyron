#include "pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView settings_view(const Menu&) noexcept
{
    return {"Settings", 4};
}

Row settings_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0: {
        Row row{.label = "UI scale", .icon = Icon::scale, .kind = RowKind::choice, .setting = Setting::scale};
        format(row, "%d%%", menu.preferences.scale);
        return row;
    }
    case 1: {
        Row row{.label = "Panel opacity", .icon = Icon::opacity, .kind = RowKind::choice, .setting = Setting::opacity};
        format(row, "%d%%", menu.preferences.opacity);
        return row;
    }
    case 2:
        return {.label = "Remember toggles", .icon = Icon::save, .kind = RowKind::toggle,
                .setting = Setting::remember, .on = menu.preferences.remember_toggles};
    default:
        return {.label = "Restore defaults", .icon = Icon::reset, .setting = Setting::reset};
    }
}

}
