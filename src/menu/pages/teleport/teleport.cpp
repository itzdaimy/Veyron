#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"
#include "gameplay/travel/landmarks.hpp"

namespace veyron::pages {

PageView teleport_view(const Menu&) noexcept
{
    return {"Teleport", 5};
}

Row teleport_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0:
        return {.label = "To waypoint", .icon = Icon::pin, .tool = Tool::waypoint,
                .note = "Travel to the waypoint on your map."};
    case 1:
        return {.label = "Places", .icon = Icon::bag, .kind = RowKind::link, .target = {PageKind::places},
                .note = "Shops, garages, banks and more."};
    case 2: {
        Row row{.label = landmarks[menu.location].name, .icon = Icon::globe, .kind = RowKind::choice,
                .tool = Tool::location, .note = "Use Left or Right to choose a landmark."};
        format(row, "%d / %d", menu.location + 1, static_cast<int>(landmarks.size()));
        return row;
    }
    case 3:
        return {.label = "To my car", .icon = Icon::car, .tool = Tool::to_my_car,
                .note = "Travel to the last vehicle you were in."};
    default:
        return {.label = "Undo teleport", .icon = Icon::reset, .tool = Tool::undo_teleport,
                .note = "Go back to where you teleported from."};
    }
}

}
