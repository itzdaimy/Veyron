#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

Icon weapon_icon(arsenal::Kind kind) noexcept
{
    switch (kind) {
    case arsenal::Kind::sniper: return Icon::focus;
    case arsenal::Kind::heavy: return Icon::rocket;
    case arsenal::Kind::melee: return Icon::knife;
    case arsenal::Kind::thrown: return Icon::grenade;
    default: return Icon::gun;
    }
}

PageView weapon_kinds_view(const Menu&) noexcept
{
    return {"Give weapon", static_cast<int>(arsenal::kind_names.size())};
}

Row weapon_kinds_row(const Menu&, int index) noexcept
{
    const auto kind = static_cast<arsenal::Kind>(index);
    Row row{.label = arsenal::kind_names[index], .icon = weapon_icon(kind), .kind = RowKind::link,
            .target = {PageKind::weapon_list, static_cast<std::uint8_t>(index)}};
    format(row, "%d", static_cast<int>(arsenal::weapons(kind).size()));
    return row;
}

PageView weapon_list_view(const Menu&, int kind) noexcept
{
    return {arsenal::kind_names[kind], static_cast<int>(arsenal::weapons(static_cast<arsenal::Kind>(kind)).size())};
}

Row weapon_list_row(const Menu&, int kind, int index) noexcept
{
    const auto& weapon = arsenal::weapons(static_cast<arsenal::Kind>(kind))[index];
    return {.label = weapon.name, .icon = weapon_icon(weapon.kind), .tool = Tool::give_weapon, .weapon = weapon.hash,
            .note = "Replaces one of the same kind if you're full."};
}

}
