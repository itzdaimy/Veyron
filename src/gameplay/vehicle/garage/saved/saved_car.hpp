#pragma once

#include "game/plate/text.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"
#include "gameplay/vehicle/customize/appearance.hpp"
#include "gameplay/vehicle/customize/stance/stance.hpp"
#include "gameplay/vehicle/customize/workshop/part_set.hpp"

namespace veyron {

struct SavedCar {
    std::uint16_t vehicle = catalog::no_vehicle;
    PlateText plate;
    std::uint8_t dirt = unknown_dirt;
    Stance stance;
    PartSet parts;

    bool operator==(const SavedCar&) const = default;
};

}
