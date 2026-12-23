#include "pages.hpp"
#include "menu/menu.hpp"
#include "menu/search/index.hpp"

namespace veyron::pages {

PageView menu_search_view(const Menu& menu) noexcept
{
    return {"Search", 1 + menu.menu_search.count};
}

Row menu_search_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return search_field(menu.menu_search, "Search the whole menu");
    const auto& entry = finder::entries()[menu.menu_search.results[static_cast<std::size_t>(index - 1)]];
    auto row = finder::current_row(menu, entry);
    row.detail = entry.page_title;
    if (!entry.place.empty() && (row.kind == RowKind::choice || row.note.empty()))
        row.note = entry.place;
    return row;
}

}
