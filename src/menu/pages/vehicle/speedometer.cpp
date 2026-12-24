#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView speedometer_view(const Menu&) noexcept
{
    return {"Speedometer", 3};
}

Row speedometer_row(const Menu& menu, int index) noexcept
{
    const auto& options = menu.preferences.speedometer;
    switch (index) {
    case 0:
        return {.label = "Show speedometer", .icon = Icon::gauge, .kind = RowKind::toggle,
                .setting = Setting::speedometer, .note = "Your speed, while this menu is closed.",
                .on = options.shown};
    case 1: {
        Row row{.label = "Units", .icon = Icon::speed, .kind = RowKind::choice, .setting = Setting::speed_unit,
                .note = "Also used for distances in Places."};
        format(row, "%s", unit_names[static_cast<std::size_t>(options.unit)].data());
        return row;
    }
    default: {
        Row row{.label = "Position", .icon = Icon::scale, .kind = RowKind::choice, .setting = Setting::dash_spot,
                .note = "Its size follows the UI scale."};
        format(row, "%s", dash_spot_names[static_cast<std::size_t>(options.spot)].data());
        return row;
    }
    }
}

}
