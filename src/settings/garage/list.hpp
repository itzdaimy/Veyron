#pragma once

#include "game/plate/text.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"
#include "settings/named_files.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct ParkedCar {
    std::array<char, longest_name + 1> label{};
    std::uint16_t vehicle = catalog::no_vehicle;
    PlateText plate;

    std::string_view name() const noexcept { return label.data(); }
};

struct GarageList {
    static constexpr std::size_t capacity = 50;

    std::array<ParkedCar, capacity> cars{};
    std::uint8_t count = 0;

    const ParkedCar* at(int index) const noexcept
    {
        return index >= 0 && index < count ? &cars[static_cast<std::size_t>(index)] : nullptr;
    }
};

}
