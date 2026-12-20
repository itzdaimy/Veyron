#pragma once

#include "input/navigation.hpp"
#include "settings/preferences.hpp"

namespace veyron {

enum class Page : std::uint8_t { home, settings, controls };

struct Menu {
    Page page = Page::home;
    std::uint8_t row = 0;
    std::uint8_t first_row = 0;
    Preferences preferences;
    Prompts prompts = Prompts::keyboard;
    bool save_failed = false;

    int rows() const noexcept { return page == Page::controls ? 6 : 3; }
    int visible_rows() const noexcept { return page == Page::controls ? 4 : 3; }
    void home() noexcept;
    bool handle(Action action) noexcept;
};

}
