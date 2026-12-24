#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace veyron::parts {

enum class Group : std::uint8_t { performance, body, wheels, lights, interior, stickers, police };

inline constexpr std::array<std::string_view, 7> group_names = {
    "Performance", "Body", "Wheels & tires", "Lights", "Windows & interior", "Stickers & wraps", "Police"
};

struct Slot {
    std::uint32_t hash;
    Group group;
    std::string_view name;
};

std::span<const Slot> slots() noexcept;

}
