#include "pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row categories[] = {
    {.label = "Search", .icon = Icon::search, .kind = RowKind::link, .target = {PageKind::menu_search}},
    {.label = "Player", .icon = Icon::person, .kind = RowKind::link, .target = {PageKind::player}},
    {.label = "Weapons", .icon = Icon::gun, .kind = RowKind::link, .target = {PageKind::weapons}},
    {.label = "Vehicle", .icon = Icon::car, .kind = RowKind::link, .target = {PageKind::vehicle}},
    {.label = "Teleport", .icon = Icon::pin, .kind = RowKind::link, .target = {PageKind::teleport}},
    {.label = "World", .icon = Icon::globe, .kind = RowKind::link, .target = {PageKind::world}},
    {.label = "Camera", .icon = Icon::camera, .kind = RowKind::link, .target = {PageKind::camera}},
    {.label = "Profiles", .icon = Icon::save, .kind = RowKind::link, .target = {PageKind::profiles}},
    {.label = "Settings", .icon = Icon::sliders, .kind = RowKind::link, .target = {PageKind::settings}},
    {.label = "Controls", .icon = Icon::pad, .kind = RowKind::link, .target = {PageKind::controls}},
    {.label = "Close menu", .icon = Icon::exit, .kind = RowKind::close}
};

PageView home_view(const Menu&) noexcept
{
    return {"Home", static_cast<int>(std::size(categories))};
}

Row home_row(const Menu&, int index) noexcept
{
    return categories[index];
}

}
