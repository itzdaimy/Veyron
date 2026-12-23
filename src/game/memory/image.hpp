#pragma once

#include <vise.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace veyron::memory {

struct Opening {
    std::uint32_t offset;
    std::array<std::uint8_t, 16> bytes;
};

std::optional<vise_target_image_info_v1> known_image(vise::Host host) noexcept;
const Opening* first_difference(std::uintptr_t base, std::span<const Opening> openings) noexcept;

}
