#pragma once

#include "car_file.hpp"
#include "list.hpp"
#include "gameplay/result.hpp"

#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace veyron {

class Garage {
public:
    Garage() = default;
    explicit Garage(std::filesystem::path folder) : directory(std::move(folder)) {}

    void refresh();
    ToolResult park(const SavedCar& car, int& index);
    ToolResult replace(int index, const SavedCar& car);
    ToolResult rename(int index, std::string_view wanted, int& moved);
    ToolResult remove(int index);

    const SavedCar* car(int index) const noexcept;
    GarageList list() const noexcept;
    std::vector<std::string> take_warnings();

private:
    struct Entry {
        std::string name;
        SavedCar car;
        std::filesystem::path path;
    };

    Entry* at(int index) noexcept;
    bool name_taken(std::string_view name) const noexcept;
    ToolResult store(std::string_view wanted, const SavedCar& car, std::filesystem::path& path);
    int position(const std::filesystem::path& path) const noexcept;
    void warn(const std::filesystem::path& file, std::string_view problem);

    std::filesystem::path directory;
    std::vector<Entry> entries;
    std::set<std::filesystem::path> reported;
    std::vector<std::string> warnings;
};

}
