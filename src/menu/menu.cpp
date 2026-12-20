#include "menu.hpp"
#include "gameplay/travel/landmarks.hpp"

#include <algorithm>

namespace veyron {

static constexpr Entry categories[] = {
    {"Player", Icon::person, Page::player},
    {"Vehicle", Icon::car, Page::vehicle},
    {"Teleport", Icon::pin, Page::teleport},
    {"World", Icon::globe, Page::world},
    {"Settings", Icon::sliders, Page::settings},
    {"Controls", Icon::pad, Page::controls},
    {"Close menu", Icon::exit}
};

std::span<const Entry> Menu::entries() const noexcept
{
    static constexpr Entry player[] = {
        {"Clear wanted & heat", Icon::star, Page::home, Tool::clear_wanted},
        {"God mode", Icon::shield, Page::home, Tool::none, Toggle::god_mode},
        {"Never wanted", Icon::star, Page::home, Tool::none, Toggle::never_wanted},
        {"Infinite stamina", Icon::bolt, Page::home, Tool::none, Toggle::infinite_stamina}
    };
    static constexpr Entry vehicle[] = {
        {"Repair vehicle", Icon::car, Page::home, Tool::repair},
        {"Vehicle god mode", Icon::shield, Page::home, Tool::none, Toggle::vehicle_god_mode},
        {"Auto flip", Icon::flip, Page::home, Tool::none, Toggle::auto_flip}
    };
    static constexpr Entry teleport[] = {
        {"To waypoint", Icon::pin, Page::home, Tool::waypoint},
        {"Location", Icon::globe, Page::home, Tool::location},
        {"Undo teleport", Icon::reset, Page::home, Tool::undo_teleport}
    };
    static constexpr Entry world[] = {{"Time of day", Icon::clock, Page::home, Tool::set_time}};
    static constexpr Entry settings[] = {
        {.label = "UI scale", .icon = Icon::scale, .setting = Setting::scale},
        {.label = "Panel opacity", .icon = Icon::opacity, .setting = Setting::opacity},
        {.label = "Remember toggles", .icon = Icon::save, .setting = Setting::remember},
        {.label = "Restore defaults", .icon = Icon::reset, .setting = Setting::reset}
    };
    switch (page) {
    case Page::home: return categories;
    case Page::player: return player;
    case Page::vehicle: return vehicle;
    case Page::teleport: return teleport;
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

Toggle Menu::selected_toggle() const noexcept
{
    const auto items = entries();
    return row < items.size() ? items[row].toggle : Toggle::none;
}

Setting Menu::selected_setting() const noexcept
{
    const auto items = entries();
    return row < items.size() ? items[row].setting : Setting::none;
}

void Menu::home() noexcept
{
    page = Page::home;
    first_row = row = 0;
    result = ToolResult::none;
}

bool Menu::handle(Action action) noexcept
{
    const bool adjust = action == Action::left || action == Action::right;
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
    } else if (action == Action::select && selected_toggle() != Toggle::none) {
        preferences.toggles ^= bit(selected_toggle());
    } else if (adjust && selected_tool() == Tool::set_time) {
        hour = static_cast<std::uint8_t>((hour + (action == Action::left ? 23 : 1)) % 24);
        result = ToolResult::none;
    } else if (adjust && selected_tool() == Tool::location) {
        const auto count = static_cast<int>(landmarks.size());
        location = static_cast<std::uint8_t>((location + (action == Action::left ? count - 1 : 1)) % count);
        result = ToolResult::none;
    } else if (page == Page::settings) {
        const auto setting = selected_setting();
        if (setting == Setting::reset && action == Action::select) {
            const auto toggles = preferences.toggles;
            preferences = {};
            preferences.toggles = toggles;
        } else if (setting == Setting::remember && action == Action::select) {
            preferences.remember_toggles = !preferences.remember_toggles;
        } else if ((setting == Setting::scale || setting == Setting::opacity) && (adjust || action == Action::select)) {
            const bool scale = setting == Setting::scale;
            auto& value = scale ? preferences.scale : preferences.opacity;
            const int minimum = scale ? 80 : 60;
            const int maximum = scale ? 125 : 100;
            const int next = value + (action == Action::left ? -5 : 5);
            value = static_cast<std::uint8_t>(action == Action::select && next > maximum
                                              ? minimum : std::clamp(next, minimum, maximum));
        }
    }
    return true;
}

}
