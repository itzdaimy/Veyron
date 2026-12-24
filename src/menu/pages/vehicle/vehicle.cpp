#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row vehicle_rows[] = {
    {.label = "Spawn vehicle", .icon = Icon::car, .kind = RowKind::link, .target = {PageKind::spawn},
     .note = "Browse, search and pin cars to spawn."},
    {.label = "My garage", .icon = Icon::house, .kind = RowKind::link, .target = {PageKind::garage},
     .note = "Save your cars and get them back later."},
    {.label = "Customize", .icon = Icon::brush, .kind = RowKind::link, .target = {PageKind::customize},
     .note = "Paint, parts, stance, lights and plate."},
    {.label = "Performance", .icon = Icon::gauge, .kind = RowKind::link, .target = {PageKind::performance},
     .note = "Power, top speed, drift, nitrous and more."},
    {.label = "Drive to waypoint", .icon = Icon::wheel, .kind = RowKind::link, .target = {PageKind::autopilot},
     .note = "Let your car drive itself."},
    {.label = "Speedometer", .icon = Icon::speed, .kind = RowKind::link, .target = {PageKind::speedometer},
     .note = "Shows your speed on screen."},
    {.label = "Bring my car", .icon = Icon::key, .tool = Tool::bring_car,
     .note = "Puts your last car or bike in front of you."},
    {.label = "Repair vehicle", .icon = Icon::wrench, .tool = Tool::repair,
     .note = "Fix your current vehicle and its tires."},
    {.label = "Wash vehicle", .icon = Icon::drop, .tool = Tool::wash,
     .note = "Clean the dirt off your current vehicle."},
    {.label = "Vehicle god mode", .icon = Icon::shield, .kind = RowKind::toggle, .toggle = Toggle::vehicle_god_mode,
     .note = "Repairs and protects your current vehicle."},
    {.label = "Auto flip", .icon = Icon::flip, .kind = RowKind::toggle, .toggle = Toggle::auto_flip,
     .note = "Rights your vehicle after a rollover."}
};

PageView vehicle_view(const Menu&) noexcept
{
    return {"Vehicle", static_cast<int>(std::size(vehicle_rows))};
}

Row vehicle_row(const Menu& menu, int index) noexcept
{
    return toggle_row(menu, vehicle_rows[index]);
}

}
