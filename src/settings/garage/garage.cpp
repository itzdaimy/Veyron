#include "garage.hpp"
#include "settings/file.hpp"

#include <algorithm>
#include <system_error>
#include <utility>

namespace veyron {

namespace fs = std::filesystem;

static std::string vehicle_name(const SavedCar& car)
{
    const auto* vehicle = catalog::vehicle(car.vehicle);
    const auto name = vehicle ? clean_name(vehicle->name) : std::string{};
    return name.empty() ? "Car" : name;
}

void Garage::warn(const fs::path& file, std::string_view problem)
{
    if (reported.insert(file).second)
        warnings.push_back("Veyron: skipped saved car " + plain_text(file.filename().wstring()).substr(0, 60) + ", " +
                           std::string(problem));
}

std::vector<std::string> Garage::take_warnings()
{
    return std::exchange(warnings, {});
}

Garage::Entry* Garage::at(int index) noexcept
{
    return index >= 0 && index < static_cast<int>(entries.size()) ? &entries[static_cast<std::size_t>(index)] : nullptr;
}

const SavedCar* Garage::car(int index) const noexcept
{
    const auto* entry = const_cast<Garage*>(this)->at(index);
    return entry ? &entry->car : nullptr;
}

GarageList Garage::list() const noexcept
{
    GarageList list;
    for (const auto& entry : entries) {
        auto& car = list.cars[list.count++];
        entry.name.copy(car.label.data(), longest_name);
        car.vehicle = entry.car.vehicle;
        car.plate = entry.car.plate;
    }
    return list;
}

bool Garage::name_taken(std::string_view name) const noexcept
{
    return std::any_of(entries.begin(), entries.end(), [name](const Entry& entry) { return same_name(entry.name, name); });
}

int Garage::position(const fs::path& path) const noexcept
{
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const Entry& entry) { return entry.path == path; });
    return found == entries.end() ? -1 : static_cast<int>(found - entries.begin());
}

void Garage::refresh()
{
    entries.clear();
    for (const auto& path : json_files(directory)) {
        const auto text = read_named_file(path);
        auto file = text ? read_car(*text) : std::nullopt;
        if (!file) {
            warn(path, "it is not a Veyron car");
            continue;
        }
        if (entries.size() == GarageList::capacity) {
            warn(path, "there are already 50");
            continue;
        }
        const auto wanted = file->name.empty() ? vehicle_name(file->car) : file->name;
        auto name = wanted;
        for (int number = 2; name_taken(name); ++number)
            name = numbered(wanted, number);
        entries.push_back({name, file->car, path});
    }
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return sorts_before(a.name, b.name); });
}

ToolResult Garage::store(std::string_view wanted, const SavedCar& car, fs::path& path)
{
    if (!make_folder(directory))
        return ToolResult::car_failed;
    std::string name(wanted);
    std::error_code error;
    path = directory / json_file_name(name, "Car");
    for (int number = 2; name_taken(name) || fs::exists(path, error); ++number) {
        name = numbered(wanted, number);
        path = directory / json_file_name(name, "Car");
    }
    return write_file(path, write_car(name, car), Existing::keep) ? ToolResult::car_saved : ToolResult::car_failed;
}

ToolResult Garage::park(const SavedCar& car, int& index)
{
    refresh();
    if (entries.size() == GarageList::capacity)
        return ToolResult::cars_full;
    fs::path path;
    const auto result = store(vehicle_name(car), car, path);
    if (result == ToolResult::car_saved) {
        refresh();
        index = position(path);
    }
    return result;
}

ToolResult Garage::replace(int index, const SavedCar& car)
{
    auto* entry = at(index);
    if (!entry || !write_file(entry->path, write_car(entry->name, car), Existing::replace))
        return ToolResult::car_failed;
    entry->car = car;
    return ToolResult::car_saved;
}

ToolResult Garage::rename(int index, std::string_view wanted, int& moved)
{
    auto* entry = at(index);
    const auto name = clean_name(wanted);
    if (!entry)
        return ToolResult::car_failed;
    moved = index;
    if (name.empty() || name == entry->name)
        return ToolResult::none;
    const auto before = entry->path;
    if (same_name(name, entry->name)) {
        if (!write_file(before, write_car(name, entry->car), Existing::replace))
            return ToolResult::car_failed;
        entry->name = name;
        return ToolResult::car_renamed;
    }
    fs::path path;
    if (store(name, entry->car, path) != ToolResult::car_saved)
        return ToolResult::car_failed;
    std::error_code error;
    fs::remove(before, error);
    refresh();
    moved = position(path);
    return error ? ToolResult::car_failed : ToolResult::car_renamed;
}

ToolResult Garage::remove(int index)
{
    std::error_code error;
    const auto* entry = at(index);
    if (!entry || !fs::remove(entry->path, error))
        return ToolResult::car_failed;
    entries.erase(entries.begin() + index);
    return ToolResult::car_deleted;
}

}
