#pragma once

#include "car_file.hpp"
#include "list.hpp"
#include "settings/library.hpp"

namespace veyron {

struct CarFiles {
    using File = CarFile;
    using Value = SavedCar;

    static constexpr auto value = &CarFile::car;
    static constexpr std::string_view noun = "saved car";
    static constexpr std::string_view expected = "a Veyron car";
    static constexpr std::string_view prefix = "Car";
    static constexpr std::size_t capacity = GarageList::capacity;
    static constexpr auto saved = ToolResult::car_saved;
    static constexpr auto full = ToolResult::cars_full;
    static constexpr auto renamed = ToolResult::car_renamed;
    static constexpr auto deleted = ToolResult::car_deleted;
    static constexpr auto failed = ToolResult::car_failed;

    static std::optional<CarFile> read(std::string_view text) { return read_car(text); }
    static std::string write(std::string_view name, const SavedCar& car) { return write_car(name, car); }
    static std::string usual_name(const SavedCar& car);
};

class Garage : public Library<CarFiles> {
public:
    using Library::Library;

    ToolResult park(const SavedCar& car, int& index) { return save(car, index); }
    const SavedCar* car(int index) const noexcept { return value(index); }
    GarageList list() const noexcept;
};

}
