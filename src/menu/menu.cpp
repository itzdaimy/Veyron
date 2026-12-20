#include "menu.hpp"

#include <algorithm>

namespace veyron {

static constexpr Entry categories[] = {
    {"Player", Icon::person, Page::player},
    {"Vehicle", Icon::car, Page::vehicle},
    {"World", Icon::globe, Page::world},
    {"Settings", Icon::sliders, Page::settings},
    {"Controls", Icon::pad, Page::controls},
    {"Close menu", Icon::exit}
};

std::span<const Entry> Menu::entries() const noexcept
{
    static constexpr Entry player[] = {{"Clear wanted & heat", Icon::star, Page::home, Tool::clear_wanted}};
    static constexpr Entry vehicle[] = {{"Repair vehicle", Icon::car, Page::home, Tool::repair}};
    static constexpr Entry world[] = {{"Time of day", Icon::clock, Page::home, Tool::set_time}};
    static constexpr Entry settings[] = {
        {"UI scale", Icon::scale}, {"Panel opacity", Icon::opacity}, {"Restore defaults", Icon::reset}
    };
    switch (page) {
    case Page::home: return categories;
    case Page::player: return player;
    case Page::vehicle: return vehicle;
    case Page::world: return world;
    case Page::settings: return settings;
    case Page::controls: return {};
    }
    return {};
}

int Menu::rows() const noexcept
{
    return page == Page::controls ? 6 : static_cast<int>(entries().size());
}

Tool Menu::selected_tool() const noexcept
{
    const auto items = entries();
    return row < items.size() ? items[row].tool : Tool::none;
}

void Menu::home() noexcept
{
    page = Page::home;
    first_row = row = 0;
    result = ToolResult::none;
}

bool Menu::handle(Action action) noexcept
{
    if (action == Action::back) {
        if (page == Page::home)
            return false;
        const auto previous = page;
        home();
        while (row + 1 < rows() && categories[row].destination != previous)
            ++row;
        if (row >= visible_rows())
            first_row = static_cast<std::uint8_t>(row + 1 - visible_rows());
    } else if (action == Action::up || action == Action::down) {
        if (rows() == 1)
            return true;
        result = ToolResult::none;
        const int offset = action == Action::up ? -1 : 1;
        row = static_cast<std::uint8_t>((row + rows() + offset) % rows());
        if (row < first_row)
            first_row = row;
        else if (row >= first_row + visible_rows())
            first_row = static_cast<std::uint8_t>(row + 1 - visible_rows());
    } else if (page == Page::home && action == Action::select) {
        const auto next = categories[row].destination;
        if (next == Page::home)
            return false;
        page = next;
        first_row = row = 0;
    } else if (page == Page::world &&
               (action == Action::left || action == Action::right)) {
        hour = static_cast<std::uint8_t>((hour + (action == Action::left ? 23 : 1)) % 24);
        result = ToolResult::none;
    } else if (page == Page::settings) {
        if (row == 2 && action == Action::select) {
            preferences = {};
        } else if (row < 2 && (action == Action::left || action == Action::right || action == Action::select)) {
            auto& value = row == 0 ? preferences.scale : preferences.opacity;
            const int minimum = row == 0 ? 80 : 60;
            const int maximum = row == 0 ? 125 : 100;
            const int next = value + (action == Action::left ? -5 : 5);
            value = static_cast<std::uint8_t>(action == Action::select && next > maximum
                                              ? minimum : std::clamp(next, minimum, maximum));
        }
    }
    return true;
}

}
