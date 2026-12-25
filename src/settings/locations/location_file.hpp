#pragma once

#include "gameplay/travel/saved/spot.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace veyron {

struct LocationFile {
    std::string name;
    SavedSpot spot;
};

std::optional<LocationFile> read_location(std::string_view text);
std::string write_location(std::string_view name, const SavedSpot& spot);

}
