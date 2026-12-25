#pragma once

#include <vise_game.hpp>

#include <cstdint>
#include <string_view>

namespace veyron {

enum class Character : std::uint8_t { none, jason, lucia };

Character playing_as(vise::game::NativeInvoker game) noexcept;

constexpr std::string_view name_of(Character character) noexcept
{
    switch (character) {
    case Character::jason: return "Jason";
    case Character::lucia: return "Lucia";
    default: return {};
    }
}

}
