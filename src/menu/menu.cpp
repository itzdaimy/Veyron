#include "menu.hpp"
#include "pages/pages.hpp"
#include "gameplay/travel/landmarks.hpp"

#include <algorithm>

namespace veyron {

int Menu::rows() const noexcept
{
    return pages::view(*this, page()).rows;
}

Row Menu::selected() const noexcept
{
    return pages::row(*this, page(), row());
}

bool Menu::has_note() const noexcept
{
    return result != ToolResult::none || !selected().note.empty();
}

bool Menu::car_list() const noexcept
{
    switch (page().kind) {
    case PageKind::class_cars:
    case PageKind::favorites:
    case PageKind::recent:
        return true;
    default:
        return false;
    }
}

void Menu::home() noexcept
{
    navigator.reset();
    result = ToolResult::none;
}

Command Menu::handle(Action action) noexcept
{
    const auto current = selected();
    switch (action) {
    case Action::none:
        return {};
    case Action::back:
        result = ToolResult::none;
        if (!navigator.back())
            return {Command::Kind::close};
        return {};
    case Action::up:
    case Action::down:
        if (rows() > 1) {
            result = ToolResult::none;
            navigator.move(action == Action::up ? -1 : 1, rows(), true);
        }
        return {};
    case Action::left:
    case Action::right:
        adjust(current, action == Action::left ? -1 : 1, false);
        return {};
    case Action::pin:
        pin(current);
        return {};
    case Action::select:
        return choose(current);
    }
    return {};
}

Command Menu::choose(const Row& row) noexcept
{
    switch (row.kind) {
    case RowKind::close:
        return {Command::Kind::close};
    case RowKind::link:
        if (row.target.kind == PageKind::search && prompts != Prompts::keyboard) {
            result = ToolResult::needs_keyboard;
            return {};
        }
        result = ToolResult::none;
        if (navigator.open(row.target) && row.target.kind == PageKind::search)
            refresh_search();
        return {};
    case RowKind::car:
        return {Command::Kind::spawn, Tool::none, 0, row.vehicle};
    case RowKind::toggle:
        if (row.toggle != Toggle::none)
            preferences.toggles ^= bit(row.toggle);
        else if (row.option != SpawnOption::none)
            preferences.spawn_options ^= bit(row.option);
        else if (row.setting == Setting::remember)
            preferences.remember_toggles = !preferences.remember_toggles;
        return {};
    default:
        break;
    }
    if (row.setting == Setting::reset) {
        auto kept = Preferences{};
        kept.toggles = preferences.toggles;
        kept.favorites = preferences.favorites;
        kept.recent = preferences.recent;
        preferences = kept;
        return {};
    }
    if (row.setting == Setting::scale || row.setting == Setting::opacity) {
        adjust(row, 1, true);
        return {};
    }
    if (row.tool != Tool::none)
        return {Command::Kind::tool, row.tool, row.tool == Tool::location ? location : hour};
    return {};
}

void Menu::adjust(const Row& row, int step, bool cycle) noexcept
{
    if (row.tool == Tool::set_time) {
        hour = static_cast<std::uint8_t>((hour + 24 + step) % 24);
        result = ToolResult::none;
    } else if (row.tool == Tool::location) {
        const auto count = static_cast<int>(landmarks.size());
        location = static_cast<std::uint8_t>((location + count + step) % count);
        result = ToolResult::none;
    } else if (row.setting == Setting::scale || row.setting == Setting::opacity) {
        const bool scale = row.setting == Setting::scale;
        auto& value = scale ? preferences.scale : preferences.opacity;
        const int minimum = scale ? 80 : 60;
        const int maximum = scale ? 125 : 100;
        const int next = value + 5 * step;
        value = static_cast<std::uint8_t>(cycle && next > maximum ? minimum : std::clamp(next, minimum, maximum));
    } else if (car_list() || (typing() && row.kind == RowKind::car)) {
        result = ToolResult::none;
        navigator.move(step * Navigator::window, rows(), false);
    }
}

void Menu::pin(const Row& entry) noexcept
{
    if (entry.kind != RowKind::car)
        return;
    auto& favorites = preferences.favorites;
    if (favorites.remove(entry.vehicle)) {
        result = ToolResult::unpinned;
        if (page().kind == PageKind::favorites)
            navigator.select(row(), rows());
    } else {
        result = favorites.add(entry.vehicle) ? ToolResult::pinned : ToolResult::favorites_full;
    }
}

void Menu::type(char letter) noexcept
{
    if (!typing())
        return;
    auto& query = search;
    if (letter == '\b' || letter == erase_only) {
        if (!query.length) {
            if (letter == '\b') {
                navigator.back();
                result = ToolResult::none;
            }
            return;
        }
        query.text[--query.length] = 0;
    } else if (query.length < catalog::max_query) {
        query.text[query.length++] = letter;
    } else {
        return;
    }
    refresh_search();
}

void Menu::refresh_search() noexcept
{
    search.count = static_cast<std::uint8_t>(catalog::search(search.query(), search.results));
    result = ToolResult::none;
    navigator.select(search.count ? 1 : 0, rows());
}

}
