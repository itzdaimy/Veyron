#include "pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row weapon_rows[] = {
    {.label = "Infinite ammo", .icon = Icon::bullet, .kind = RowKind::toggle, .toggle = Toggle::infinite_ammo,
     .note = "No weapon runs out of ammo."},
    {.label = "No reload", .icon = Icon::flip, .kind = RowKind::toggle, .toggle = Toggle::no_reload,
     .note = "Keep shooting without reloading."},
    {.label = "Refill ammo", .icon = Icon::plus, .tool = Tool::refill_ammo,
     .note = "Fill up the weapon you are holding."},
    {.label = "Damage", .icon = Icon::bolt, .kind = RowKind::choice, .setting = Setting::damage,
     .note = "Counts for guns, melee and explosives."},
    {.label = "Special ammo", .icon = Icon::flame, .kind = RowKind::choice, .setting = Setting::special_ammo,
     .note = "Explosive ammo can hurt you up close."}
};

PageView weapons_view(const Menu&) noexcept
{
    return {"Weapons", static_cast<int>(std::size(weapon_rows))};
}

static const char* ammo_name(SpecialAmmo ammo) noexcept
{
    switch (ammo) {
    case SpecialAmmo::explosive: return "Explosive";
    case SpecialAmmo::fire: return "Fire";
    default: return "Off";
    }
}

Row weapons_row(const Menu& menu, int index) noexcept
{
    auto row = toggle_row(menu, weapon_rows[index]);
    const auto& weapons = menu.preferences.weapons;
    if (row.setting == Setting::damage)
        format(row, "%dx", weapons.damage);
    else if (row.setting == Setting::special_ammo)
        format(row, "%s", ammo_name(weapons.ammo));
    return row;
}

}
