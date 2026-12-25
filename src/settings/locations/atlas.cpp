#include "atlas.hpp"

namespace veyron {

static constexpr float close_by = 100.f;

std::string LocationFiles::usual_name(const SavedSpot& spot)
{
    const auto* place = places::nearest({spot.x, spot.y}, close_by);
    const auto name = place ? clean_name(places::short_name(*place)) : std::string{};
    return name.empty() ? "Location" : name;
}

LocationList Atlas::list() const noexcept
{
    LocationList list;
    for (const auto& [file, path] : all()) {
        auto& location = list.locations[list.count++];
        file.name.copy(location.label.data(), longest_name);
        location.spot = {file.spot.x, file.spot.y};
    }
    return list;
}

}
