#pragma once

#include "game/parts/parts.hpp"
#include "gameplay/vehicle/customize/names/slots.hpp"

#include <array>
#include <cstdint>

namespace veyron {

inline constexpr std::uint8_t no_slot = 0xFF;

struct CarSlot {
    std::uint8_t slot = no_slot;
    std::uint16_t choices = 0;
};

struct PartShelf {
    static constexpr std::size_t most_slots = 176;

    std::array<CarSlot, most_slots> slots{};
    std::uint8_t count = 0;
    bool in_car = false;
    std::uint8_t open = no_slot;
    std::uint32_t fitted = 0;
    HashList choices;

    int in_group(parts::Group group) const noexcept
    {
        int found = 0;
        for (std::size_t i = 0; i < count; ++i)
            found += parts::slots()[slots[i].slot].group == group;
        return found;
    }

    const CarSlot* at(parts::Group group, int index) const noexcept
    {
        for (std::size_t i = 0; i < count; ++i) {
            if (parts::slots()[slots[i].slot].group == group && index-- == 0)
                return &slots[i];
        }
        return nullptr;
    }
};

}
