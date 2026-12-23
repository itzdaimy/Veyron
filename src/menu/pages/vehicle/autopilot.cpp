#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView autopilot_view(const Menu&) noexcept
{
    return {"Drive to waypoint", 3};
}

Row autopilot_row(const Menu& menu, int index) noexcept
{
    const auto& drive = menu.preferences.drive;
    switch (index) {
    case 0:
        if (menu.driving)
            return {.label = "Stop driving", .icon = Icon::pause, .tool = Tool::drive,
                    .note = "Or just steer, brake or accelerate."};
        return {.label = "Start driving", .icon = Icon::wheel, .tool = Tool::drive,
                .note = "Follows the GPS route to your waypoint."};
    case 1: {
        Row row{.label = "Style", .icon = Icon::sliders, .kind = RowKind::choice, .setting = Setting::drive_style,
                .note = "Fast overtakes and ignores red lights."};
        format(row, drive.style == DriveStyle::fast ? "Fast" : "Calm");
        return row;
    }
    default: {
        Row row{.label = "Speed", .icon = Icon::speed, .kind = RowKind::choice, .setting = Setting::drive_speed,
                .note = "It slows down near the end."};
        format(row, "%d km/h", drive.speed);
        return row;
    }
    }
}

}
