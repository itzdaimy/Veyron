#pragma once

#include "list.hpp"
#include "outfit_file.hpp"
#include "settings/library.hpp"

namespace veyron {

struct OutfitFiles {
    using File = OutfitFile;
    using Value = Outfit;

    static constexpr auto value = &OutfitFile::outfit;
    static constexpr std::string_view noun = "outfit";
    static constexpr std::string_view expected = "a Veyron outfit";
    static constexpr std::string_view prefix = "Outfit";
    static constexpr std::size_t capacity = OutfitList::capacity;
    static constexpr auto saved = ToolResult::outfit_saved;
    static constexpr auto full = ToolResult::outfits_full;
    static constexpr auto renamed = ToolResult::outfit_renamed;
    static constexpr auto deleted = ToolResult::outfit_deleted;
    static constexpr auto failed = ToolResult::outfit_failed;

    static std::optional<OutfitFile> read(std::string_view text) { return read_outfit(text); }
    static std::string write(std::string_view name, const Outfit& outfit) { return write_outfit(name, outfit); }
    static std::string usual_name(const Outfit& outfit);
};

class Closet : public Library<OutfitFiles> {
public:
    using Library::Library;

    const Outfit* outfit(int index) const noexcept { return value(index); }
    OutfitList list() const noexcept;
};

}
