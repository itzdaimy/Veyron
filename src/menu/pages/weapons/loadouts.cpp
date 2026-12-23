#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static bool own_slot(const Menu& menu) noexcept
{
    return menu.loadout < own_loadouts;
}

static const Loadout& chosen(const Menu& menu) noexcept
{
    return loadout(menu.preferences.loadouts, menu.loadout);
}

static int actions(const Menu& menu) noexcept
{
    return own_slot(menu) ? 3 : 2;
}

PageView loadouts_view(const Menu& menu) noexcept
{
    return {"Loadouts", actions(menu) + chosen(menu).count};
}

static Row picker(const Menu& menu) noexcept
{
    Row row{.label = "Loadout", .icon = Icon::crate, .kind = RowKind::choice, .setting = Setting::loadout,
            .note = chosen(menu).empty() ? "Empty. Save what you carry first." : "Its weapons are listed below."};
    if (own_slot(menu)) {
        format(row, "Mine %d", menu.loadout + 1);
    } else {
        const auto name = presets[menu.loadout - own_loadouts].name;
        format(row, "%.*s", static_cast<int>(name.size()), name.data());
    }
    return row;
}

Row loadouts_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return picker(menu);
    if (index == 1)
        return {.label = "Get loadout", .icon = Icon::download, .tool = Tool::get_loadout,
                .note = "Replaces weapons of the same kind."};
    if (index < actions(menu))
        return {.label = "Save what I carry", .icon = Icon::save, .tool = Tool::save_loadout,
                .note = "Overwrites this slot, without attachments."};
    const auto* weapon = arsenal::find(chosen(menu).weapons[index - actions(menu)]);
    if (!weapon)
        return {.label = "Unknown weapon", .icon = Icon::gun, .kind = RowKind::info};
    return {.label = weapon->name, .icon = weapon_icon(weapon->kind), .kind = RowKind::info};
}

}
