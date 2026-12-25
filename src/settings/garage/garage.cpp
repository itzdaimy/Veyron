#include "garage.hpp"

namespace veyron {

std::string CarFiles::usual_name(const SavedCar& car)
{
    const auto* vehicle = catalog::vehicle(car.vehicle);
    const auto name = vehicle ? clean_name(vehicle->name) : std::string{};
    return name.empty() ? "Car" : name;
}

GarageList Garage::list() const noexcept
{
    GarageList list;
    for (const auto& [file, path] : all()) {
        auto& car = list.cars[list.count++];
        file.name.copy(car.label.data(), longest_name);
        car.vehicle = file.car.vehicle;
        car.plate = file.car.plate;
    }
    return list;
}

}
