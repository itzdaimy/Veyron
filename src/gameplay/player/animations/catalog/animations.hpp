#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace veyron::animations {

enum class Kind : std::uint8_t { dance, sit, lean, lie_down, stand, smoke_drink, phone_camera, workout, work };

struct Animation {
    std::uint32_t scenario;
    std::string_view name;
    Kind kind;
};

inline constexpr std::array<std::string_view, 9> kind_names{
    "Dance", "Sit", "Lean", "Lie down", "Stand", "Smoke & drink", "Phone & camera", "Workout", "Work & chores"
};

std::span<const Animation> all() noexcept;
std::span<const Animation> of(Kind kind) noexcept;
std::size_t search(std::string_view query, std::span<std::uint16_t> results) noexcept;

}
