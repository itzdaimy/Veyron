#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row player_rows[] = {
    {.label = "Heal & armor", .icon = Icon::heart, .tool = Tool::heal,
     .note = "Full health and full body armor."},
    {.label = "God mode", .icon = Icon::shield, .kind = RowKind::toggle, .toggle = Toggle::god_mode,
     .note = "Take no damage while this is on."},
    {.label = "Invisible", .icon = Icon::hidden, .kind = RowKind::toggle, .toggle = Toggle::invisible,
     .note = "Only for show. People still notice you."},
    {.label = "Movement", .icon = Icon::speed, .kind = RowKind::link, .target = {PageKind::movement},
     .note = "Run speed, super jump and noclip."},
    {.label = "Abilities", .icon = Icon::bolt, .kind = RowKind::link, .target = {PageKind::abilities},
     .note = "Stamina, Focus and breath."},
    {.label = "Wanted & police", .icon = Icon::siren, .kind = RowKind::link, .target = {PageKind::police},
     .note = "Stars, heat and who notices you."},
    {.label = "Money", .icon = Icon::cash, .kind = RowKind::link, .target = {PageKind::money},
     .note = "Wallet, bank and stash."},
    {.label = "Animations", .icon = Icon::music, .kind = RowKind::link, .target = {PageKind::animations},
     .note = "Dance, sit, smoke and 600 more."},
    {.label = "Outfits", .icon = Icon::shirt, .kind = RowKind::link, .target = {PageKind::outfits},
     .note = "Save what you wear for later."},
    {.label = "Bodyguards", .icon = Icon::vest, .kind = RowKind::link, .target = {PageKind::bodyguards},
     .note = "People who follow and protect you."}
};

PageView player_view(const Menu&) noexcept
{
    return {"Player", static_cast<int>(std::size(player_rows))};
}

Row player_row(const Menu& menu, int index) noexcept
{
    return toggle_row(menu, player_rows[index]);
}

}
