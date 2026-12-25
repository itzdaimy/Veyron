#include "closet.hpp"

namespace veyron {

std::string OutfitFiles::usual_name(const Outfit& outfit)
{
    return std::string(name_of(outfit.character)) + " outfit";
}

OutfitList Closet::list() const noexcept
{
    OutfitList list;
    for (const auto& [file, path] : all()) {
        auto& saved = list.outfits[list.count++];
        file.name.copy(saved.label.data(), longest_name);
        saved.character = file.outfit.character;
    }
    return list;
}

}
