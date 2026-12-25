#pragma once

#include "gameplay/result.hpp"

#include <vise.hpp>

namespace veyron {

struct SavedSpot {
    float x = 0;
    float y = 0;
    float z = 0;
    float heading = 0;

    bool operator==(const SavedSpot&) const = default;
};

ToolResult stand_here(vise::Host host, SavedSpot& spot) noexcept;

}
