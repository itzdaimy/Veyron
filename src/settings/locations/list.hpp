#pragma once

#include "gameplay/travel/places/nearest.hpp"
#include "settings/named_files.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct SavedLocation {
    std::array<char, longest_name + 1> label{};
    places::Spot spot;

    std::string_view name() const noexcept { return label.data(); }
};

struct LocationList {
    static constexpr std::size_t capacity = 50;

    std::array<SavedLocation, capacity> locations{};
    std::uint8_t count = 0;

    const SavedLocation* at(int index) const noexcept
    {
        return index >= 0 && index < count ? &locations[static_cast<std::size_t>(index)] : nullptr;
    }
};

}
