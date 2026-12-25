#pragma once

#include "gameplay/player/character.hpp"
#include "settings/named_files.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct SavedOutfit {
    std::array<char, longest_name + 1> label{};
    Character character = Character::none;

    std::string_view name() const noexcept { return label.data(); }
};

struct OutfitList {
    static constexpr std::size_t capacity = 50;

    std::array<SavedOutfit, capacity> outfits{};
    std::uint8_t count = 0;

    const SavedOutfit* at(int index) const noexcept
    {
        return index >= 0 && index < count ? &outfits[static_cast<std::size_t>(index)] : nullptr;
    }
};

}
