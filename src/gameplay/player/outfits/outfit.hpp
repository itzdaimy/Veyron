#pragma once

#include "gameplay/player/character.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace veyron {

struct Piece {
    std::uint32_t item = 0;
    std::uint32_t variant = 0;

    bool operator==(const Piece&) const = default;
};

struct Pieces {
    static constexpr std::size_t capacity = 128;

    std::array<Piece, capacity> items{};
    std::uint8_t count = 0;

    std::span<const Piece> view() const noexcept { return {items.data(), count}; }

    bool has(std::uint32_t item) const noexcept
    {
        const auto held = view();
        return std::any_of(held.begin(), held.end(), [item](Piece piece) { return piece.item == item; });
    }

    bool add(Piece piece) noexcept
    {
        if (count == capacity || !piece.item || has(piece.item))
            return false;
        items[count++] = piece;
        return true;
    }

    bool operator==(const Pieces&) const = default;
};

struct Outfit {
    Character character = Character::none;
    Pieces clothes;

    bool operator==(const Outfit&) const = default;
};

}
