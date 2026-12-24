#pragma once

#include "menu/model/row.hpp"
#include "gameplay/travel/places/nearest.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace veyron {

struct Menu;

namespace finder {

enum class Group : std::uint8_t { option, weapon, animation, car, place };

struct Entry {
    PageId page;
    int row = 0;
    Row option;
    Group group = Group::option;
    std::string name;
    std::string words;
    std::string_view page_title;
    std::string place;
};

std::span<const Entry> entries() noexcept;
std::size_t search(std::string_view query, std::optional<places::Spot> here,
                   std::span<std::uint16_t> results) noexcept;
Row current_row(const Menu& menu, const Entry& entry) noexcept;

}

}
