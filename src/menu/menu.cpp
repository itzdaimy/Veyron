#include "menu.hpp"

#include <algorithm>

namespace veyron {

void Menu::home() noexcept
{
    page = Page::home;
    first_row = row = 0;
}

bool Menu::handle(Action action) noexcept
{
    if (action == Action::back) {
        if (page == Page::home)
            return false;
        const auto previous = page;
        home();
        row = previous == Page::controls ? 1 : 0;
    } else if (action == Action::up || action == Action::down) {
        const int offset = action == Action::up ? -1 : 1;
        row = static_cast<std::uint8_t>((row + rows() + offset) % rows());
        if (row < first_row)
            first_row = row;
        else if (row >= first_row + visible_rows())
            first_row = static_cast<std::uint8_t>(row + 1 - visible_rows());
    } else if (page == Page::home && action == Action::select) {
        if (row == 2)
            return false;
        page = row == 0 ? Page::settings : Page::controls;
        row = 0;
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
