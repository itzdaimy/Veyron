#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row police_rows[] = {
    {.label = "Clear wanted & heat", .icon = Icon::star, .tool = Tool::clear_wanted,
     .note = "Clear stars and lingering police heat."},
    {.label = "Wanted level", .icon = Icon::siren, .kind = RowKind::choice, .tool = Tool::set_wanted,
     .note = "Use Left or Right, then select to set it."},
    {.label = "Never wanted", .icon = Icon::star, .kind = RowKind::toggle, .toggle = Toggle::never_wanted,
     .note = "Stars never build up while this is on."},
    {.label = "Cops ignore you", .icon = Icon::siren, .kind = RowKind::toggle, .toggle = Toggle::cops_ignore,
     .note = "Police leave you alone."},
    {.label = "Everyone ignores you", .icon = Icon::person, .kind = RowKind::toggle,
     .toggle = Toggle::everyone_ignore, .note = "Nobody reacts to what you do."},
    {.label = "Crimes give no stars", .icon = Icon::unseen, .kind = RowKind::toggle, .toggle = Toggle::no_crimes,
     .note = "Stars you already have stay."},
    {.label = "Clean record", .icon = Icon::record, .tool = Tool::clean_record,
     .note = "Clears your crimes, witnesses and record."},
    {.label = "Criminal profile", .icon = Icon::mask, .kind = RowKind::choice, .tool = Tool::set_temper,
     .note = "Changes your story save. Back up first."}
};

PageView police_view(const Menu&) noexcept
{
    return {"Wanted & police", static_cast<int>(std::size(police_rows))};
}

Row police_row(const Menu& menu, int index) noexcept
{
    auto row = toggle_row(menu, police_rows[index]);
    if (row.tool == Tool::set_wanted)
        format(row, menu.stars == 1 ? "%d star" : "%d stars", menu.stars);
    else if (row.tool == Tool::set_temper)
        format(row, "%s", menu.temper() < Temper::unknown
                              ? temper_names[static_cast<std::size_t>(menu.temper())].data() : "-");
    return row;
}

}
