#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

#include <algorithm>

namespace veyron::pages {

static constexpr std::array<std::string_view, most_guards + 1> squad_notes{
    "Nobody with you yet. Up to 7.", "1 of 7 with you.", "2 of 7 with you.", "3 of 7 with you.",
    "4 of 7 with you.", "5 of 7 with you.", "6 of 7 with you.", "7 of 7 with you."
};

PageView bodyguards_view(const Menu&) noexcept
{
    return {"Bodyguards", 6};
}

Row bodyguards_row(const Menu& menu, int index) noexcept
{
    const auto& options = menu.preferences.guards;
    switch (index) {
    case 0: {
        Row row{.label = "Hire", .icon = Icon::plus, .kind = RowKind::choice, .tool = Tool::hire_guard,
                .note = squad_notes[std::min<std::size_t>(menu.guards, most_guards)]};
        format(row, "%s", name_of(options.kind).data());
        return row;
    }
    case 1: {
        Row row{.label = "Weapon", .icon = Icon::gun, .kind = RowKind::choice, .setting = Setting::guard_weapon,
                .note = "For the ones you have and hire later."};
        format(row, "%s", name_of(options.weapon).data());
        return row;
    }
    case 2:
        return {.label = "Bodyguard god mode", .icon = Icon::shield, .kind = RowKind::toggle,
                .setting = Setting::guard_god_mode, .note = "They take no damage while this is on.",
                .on = options.god_mode};
    case 3:
        return {.label = "Bring them here", .icon = Icon::pin, .tool = Tool::bring_guards,
                .note = "Next to you, or in your vehicle."};
    case 4:
        return {.label = "Heal them", .icon = Icon::heart, .tool = Tool::heal_guards,
                .note = "Full health and full body armor."};
    default:
        return {.label = "Send them away", .icon = Icon::exit, .tool = Tool::dismiss_guards,
                .note = "Everything off does this too."};
    }
}

}
