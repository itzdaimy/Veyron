#pragma once

#include "list.hpp"
#include "location_file.hpp"
#include "settings/library.hpp"

namespace veyron {

struct LocationFiles {
    using File = LocationFile;
    using Value = SavedSpot;

    static constexpr auto value = &LocationFile::spot;
    static constexpr std::string_view noun = "location";
    static constexpr std::string_view expected = "a Veyron location";
    static constexpr std::string_view prefix = "Location";
    static constexpr std::size_t capacity = LocationList::capacity;
    static constexpr auto saved = ToolResult::location_saved;
    static constexpr auto full = ToolResult::locations_full;
    static constexpr auto renamed = ToolResult::location_renamed;
    static constexpr auto deleted = ToolResult::location_deleted;
    static constexpr auto failed = ToolResult::location_failed;

    static std::optional<LocationFile> read(std::string_view text) { return read_location(text); }
    static std::string write(std::string_view name, const SavedSpot& spot) { return write_location(name, spot); }
    static std::string usual_name(const SavedSpot& spot);
};

class Atlas : public Library<LocationFiles> {
public:
    using Library::Library;

    const SavedSpot* spot(int index) const noexcept { return value(index); }
    LocationList list() const noexcept;
};

}
