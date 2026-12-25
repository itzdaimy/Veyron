#include "settings/locations/atlas.hpp"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

namespace {

using namespace veyron;
namespace fs = std::filesystem;

fs::path folder;

std::string with_position(const std::string& position, const std::string& rest = {})
{
    return R"({"veyron_location": 1, "name": "Roof", "position": )" + position + rest + "}";
}

void test_text()
{
    const SavedSpot spot{-1204.5f, 318.25f, 71.5f, 1.5f};
    const auto read = read_location(write_location("Rooftop", spot));
    CHECK(read && read->name == "Rooftop" && read->spot == spot);
    const auto turned = read_location(with_position("[1, 2, 3]", R"(, "heading": 7.2831853)"));
    CHECK(turned && turned->spot.heading > 0.99f && turned->spot.heading < 1.01f);
    CHECK(read_location(with_position("[1, 2, 3]"))->spot.heading == 0);

    CHECK(!read_location("") && !read_location("{}") && !read_location(R"({"position": [1, 2, 3]})"));
    for (const char* position : {"[1, 2]", "[1, 2, 3, 4]", "\"1, 2, 3\"", "[1, 2, \"3\"]", "[1, 2, null]", "[1e30, 2, 3]",
                                 "[1e99, 2, 3]", "[1, -30000, 3]", "[1, 2, 9000]", "[1, 2, -900]", "{}"})
        CHECK(!read_location(with_position(position)));
}

void test_folder()
{
    Atlas atlas(folder);
    int index = -1;
    CHECK(atlas.save({-780.9f, 960, 4, 1}, index) == ToolResult::location_saved && index == 0);
    CHECK(atlas.list().at(0)->name() == "XYZ Market" && atlas.list().at(0)->spot.y == 960);
    CHECK(atlas.save({19000, 19000, 4, 1}, index) == ToolResult::location_saved && index == 0);
    CHECK(atlas.save({19000, 19000, 4, 1}, index) == ToolResult::location_saved && index == 1);
    CHECK(atlas.list().at(0)->name() == "Location" && atlas.list().at(1)->name() == "Location 2");

    CHECK(atlas.rename(0, "Yacht / deck", index) == ToolResult::location_renamed && index == 2);
    CHECK(fs::exists(folder / "Yacht deck.json") && !fs::exists(folder / "Location.json"));
    const SavedSpot moved{5, 6, 7, -1};
    CHECK(atlas.replace(2, moved) == ToolResult::location_saved && *atlas.spot(2) == moved);
    std::ofstream(folder / "broken.json") << "{\"veyron_location\": 1";
    atlas.refresh();
    CHECK(atlas.list().count == 3 && *atlas.spot(2) == moved && atlas.take_warnings().size() == 1);
    CHECK(atlas.remove(2) == ToolResult::location_deleted && atlas.list().count == 2 && !atlas.spot(2));
}

}

int main()
{
    folder = fs::temp_directory_path() / ("veyron-locations-" + std::to_string(GetCurrentProcessId()));
    fs::remove_all(folder);
    test_text();
    test_folder();
    fs::remove_all(folder);
    std::puts("location tests passed");
}
