#pragma once

#include "gameplay/tools.hpp"
#include "input/navigation.hpp"
#include "settings/preferences.hpp"

#include <span>
#include <string_view>

namespace veyron {

enum class Page : std::uint8_t { home, player, vehicle, world, settings, controls };
enum class Icon : std::uint8_t { person, car, globe, sliders, pad, exit, star, clock, scale, opacity, reset };

struct Entry {
    std::string_view label;
    Icon icon;
    Page destination = Page::home;
    Tool tool = Tool::none;
};

struct Menu {
    Page page = Page::home;
    std::uint8_t row = 0;
    std::uint8_t first_row = 0;
    Preferences preferences;
    Prompts prompts = Prompts::keyboard;
    bool save_failed = false;
    std::uint8_t hour = 12;
    ToolResult result = ToolResult::none;
    std::uint8_t heat_progress = 0;

    std::span<const Entry> entries() const noexcept;
    int rows() const noexcept;
    int visible_rows() const noexcept { return rows() > 4 ? 4 : rows(); }
    Tool selected_tool() const noexcept;
    void home() noexcept;
    bool handle(Action action) noexcept;
};

}
