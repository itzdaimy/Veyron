#pragma once

#include "gameplay/player/outfits/outfit.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace veyron {

struct OutfitFile {
    std::string name;
    Outfit outfit;
};

std::optional<OutfitFile> read_outfit(std::string_view text);
std::string write_outfit(std::string_view name, const Outfit& outfit);

}
