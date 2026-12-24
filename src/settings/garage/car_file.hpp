#pragma once

#include "gameplay/vehicle/garage/saved/saved_car.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace veyron {

struct CarFile {
    std::string name;
    SavedCar car;
};

std::optional<CarFile> read_car(std::string_view text);
std::string write_car(std::string_view name, const SavedCar& car);

}
