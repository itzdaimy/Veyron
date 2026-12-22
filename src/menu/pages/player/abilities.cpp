#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row ability_rows[] = {
    {.label = "Infinite stamina", .icon = Icon::bolt, .kind = RowKind::toggle, .toggle = Toggle::infinite_stamina,
     .note = "Sprint without running out of stamina."},
    {.label = "Infinite Focus", .icon = Icon::focus, .kind = RowKind::toggle, .toggle = Toggle::infinite_focus,
     .note = "Works once you have unlocked Focus."},
    {.label = "Infinite breath", .icon = Icon::drop, .kind = RowKind::toggle, .toggle = Toggle::infinite_breath,
     .note = "Stay underwater as long as you want."}
};

PageView abilities_view(const Menu&) noexcept
{
    return {"Abilities", static_cast<int>(std::size(ability_rows))};
}

Row abilities_row(const Menu& menu, int index) noexcept
{
    return toggle_row(menu, ability_rows[index]);
}

}
