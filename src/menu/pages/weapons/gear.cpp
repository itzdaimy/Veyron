#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static int explosives() noexcept
{
    return static_cast<int>(arsenal::weapons(arsenal::Kind::thrown).size());
}

PageView gear_view(const Menu&) noexcept
{
    return {"Explosives & gear", explosives() + 2};
}

Row gear_row(const Menu&, int index) noexcept
{
    if (index < explosives()) {
        const auto& weapon = arsenal::weapons(arsenal::Kind::thrown)[index];
        return {.label = weapon.name, .icon = weapon.name == "Molotov" ? Icon::flame : weapon_icon(weapon.kind),
                .tool = Tool::give_weapon, .weapon = weapon.hash, .note = "Gives you as many as you can carry."};
    }
    if (index == explosives())
        return {.label = "Body armor", .icon = Icon::vest, .tool = Tool::armor, .note = "Fills your body armor."};
    return {.label = "Fill all ammo", .icon = Icon::bullet, .tool = Tool::fill_all_ammo,
            .note = "Every weapon and explosive you carry."};
}

}
