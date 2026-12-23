#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

PageView search_view(const Menu& menu) noexcept
{
    return {"Search", 1 + menu.search.count};
}

Row search_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return search_field(menu.search, "Type a car name");
    auto row = car_row(menu, menu.search.results[static_cast<std::size_t>(index - 1)]);
    if (const auto* entry = catalog::vehicle(row.vehicle))
        row.detail = catalog::classes()[entry->type].label;
    row.note = "Spawns it in front of you.";
    return row;
}

}
