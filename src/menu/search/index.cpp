#include "index.hpp"
#include "menu/menu.hpp"
#include "menu/pages/pages.hpp"
#include "text/fold.hpp"

#include <algorithm>
#include <vector>

namespace veyron::finder {

namespace {

struct Stop {
    PageId page;
    std::string path;
};

std::string fold(std::string_view text)
{
    std::string folded;
    text::fold(text, [&](char letter) { folded += letter; });
    return folded;
}

bool searchable(const Row& row) noexcept
{
    if (row.kind == RowKind::link)
        return row.target.kind != PageKind::menu_search;
    return row.kind != RowKind::field && row.kind != RowKind::info && row.kind != RowKind::binding;
}

Group group_of(const Row& row) noexcept
{
    if (row.kind == RowKind::car)
        return Group::car;
    if (row.animation)
        return Group::animation;
    if (row.place != places::nowhere)
        return Group::place;
    return row.weapon ? Group::weapon : Group::option;
}

std::string_view name_of(const Row& row) noexcept
{
    return row.tool == Tool::location ? "Landmark" : row.label;
}

Entry make_entry(const Stop& stop, int index, const Row& row, std::string_view title)
{
    Entry entry{.page = stop.page, .row = index, .option = row, .group = group_of(row), .name = fold(name_of(row))};
    entry.words = entry.name + '\n';
    if (const auto* car = catalog::vehicle(row.vehicle))
        entry.words += fold(car->model) + '\n';
    if (!stop.path.empty()) {
        entry.page_title = title;
        entry.place = "In " + stop.path;
        entry.words += fold(title) + '\n';
    }
    if (entry.group == Group::option)
        entry.words += fold(row.note);
    return entry;
}

std::vector<Entry> walk_menu()
{
    const Menu menu;
    std::vector<Entry> found;
    std::vector<Stop> stops{{{PageKind::home}, {}}};
    for (std::size_t next = 0; next < stops.size(); ++next) {
        const auto stop = stops[next];
        const auto view = pages::view(menu, stop.page);
        for (int index = 0; index < view.rows; ++index) {
            const auto row = pages::row(menu, stop.page, index);
            if (!searchable(row))
                continue;
            found.push_back(make_entry(stop, index, row, view.title));
            const bool known = std::any_of(stops.begin(), stops.end(),
                                           [&](const Stop& other) { return other.page == row.target; });
            if (row.kind != RowKind::link || known)
                continue;
            const auto title = std::string(pages::view(menu, row.target).title);
            stops.push_back({row.target, stop.path.empty() ? title : stop.path + " \xE2\x80\xBA " + title});
        }
    }
    std::stable_sort(found.begin(), found.end(), [](const Entry& a, const Entry& b) { return a.group < b.group; });
    return found;
}

bool matches(const Entry& entry, std::string_view query) noexcept
{
    while (!query.empty()) {
        const auto space = query.find(' ');
        if (entry.words.find(query.substr(0, space)) == std::string::npos)
            return false;
        query.remove_prefix(space == std::string_view::npos ? query.size() : space + 1);
    }
    return true;
}

int rank(const Entry& entry, std::string_view query) noexcept
{
    const auto at = entry.name.find(query);
    return at == 0 ? 0 : at != std::string::npos ? 1 : 2;
}

bool same_option(const Row& a, const Row& b) noexcept
{
    return a.kind == b.kind && a.target == b.target && a.tool == b.tool && a.toggle == b.toggle &&
           a.setting == b.setting && a.option == b.option && a.vehicle == b.vehicle && a.weapon == b.weapon &&
           a.place == b.place && a.animation == b.animation && a.light == b.light && a.profile == b.profile &&
           a.paint == b.paint && a.stance == b.stance && a.garage == b.garage && a.outfit == b.outfit &&
           a.location == b.location;
}

}

std::span<const Entry> entries() noexcept
{
    static const auto all = [] {
        try {
            return walk_menu();
        } catch (...) {
            return std::vector<Entry>{};
        }
    }();
    return all;
}

static std::size_t first_place() noexcept
{
    static const auto first = [] {
        const auto all = entries();
        return static_cast<std::size_t>(std::find_if(all.begin(), all.end(), [](const Entry& entry) {
            return entry.group == Group::place;
        }) - all.begin());
    }();
    return first;
}

std::size_t search(std::string_view query, std::optional<places::Spot> here,
                   std::span<std::uint16_t> results) noexcept
{
    std::array<char, catalog::max_query> letters{};
    std::size_t length = 0;
    for (const char letter : query.substr(0, letters.size())) {
        if (letter != '\'' && (letter != ' ' || length))
            letters[length++] = letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
    }
    while (length && letters[length - 1] == ' ')
        --length;
    if (!length)
        return 0;

    const std::string_view wanted{letters.data(), length};
    const auto all = entries();
    std::size_t count = 0;
    for (const auto group : {Group::option, Group::weapon, Group::animation, Group::car}) {
        for (int wanted_rank = 0; wanted_rank < 3; ++wanted_rank) {
            for (std::size_t i = 0; i < all.size() && count < results.size(); ++i) {
                if (all[i].group == group && rank(all[i], wanted) == wanted_rank && matches(all[i], wanted))
                    results[count++] = static_cast<std::uint16_t>(i);
            }
        }
    }
    const auto rest = results.subspan(count);
    const auto nearby = places::search(wanted, here, rest);
    for (auto& found : rest.first(nearby))
        found = static_cast<std::uint16_t>(first_place() + found);
    return count + nearby;
}

Row current_row(const Menu& menu, const Entry& entry) noexcept
{
    if (entry.group == Group::place)
        return pages::place_row(menu, entry.option.place);
    if (const auto row = pages::row(menu, entry.page, entry.row); same_option(row, entry.option))
        return row;
    const int rows = pages::view(menu, entry.page).rows;
    for (int index = 0; index < rows; ++index) {
        if (const auto row = pages::row(menu, entry.page, index); same_option(row, entry.option))
            return row;
    }
    return {.label = entry.option.label, .icon = entry.option.icon, .kind = RowKind::link, .target = entry.page};
}

}
