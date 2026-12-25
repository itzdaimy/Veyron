#include "settings/outfits/closet.hpp"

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

Outfit sample_outfit()
{
    Outfit outfit{.character = Character::lucia};
    for (std::uint32_t item = 1; item <= Pieces::capacity; ++item)
        outfit.clothes.add({item * 0x01010101, 0x44E21C90});
    return outfit;
}

void put(const char* name, const std::string& text)
{
    std::ofstream(folder / name, std::ios::binary) << text;
}

void test_text()
{
    const auto outfit = sample_outfit();
    const auto text = write_outfit("Beach day", outfit);
    CHECK(outfit.clothes.count == Pieces::capacity && text.size() < largest_named_file);
    const auto read = read_outfit(text);
    CHECK(read && read->name == "Beach day" && read->outfit == outfit);

    CHECK(!read_outfit("") && !read_outfit("{}") && !read_outfit(R"({"veyron_car": 1, "character": "jason"})"));
    CHECK(!read_outfit(R"({"veyron_outfit": 1, "character": "jason", "clothes": {}})"));
    CHECK(!read_outfit(R"({"veyron_outfit": 1, "character": "roman", "clothes": {"AB": "1"}})"));
    const auto odd = read_outfit(R"({"veyron_outfit": 1, "character": "jason", "name": "..\\..\\x/y",
        "clothes": {"zz": "1", "0": "5", "AB": 7, "AC": "123456789", "AD": "0", "AD": "9", "AE": "F", "": "1"}})");
    CHECK(odd && odd->name == "xy" && odd->outfit.character == Character::jason);
    CHECK(odd->outfit.clothes.count == 2 && odd->outfit.clothes.view()[0] == Piece{0xAD});
    CHECK((odd->outfit.clothes.view()[1] == Piece{0xAE, 0xF}));
}

void test_folder()
{
    Closet closet(folder);
    closet.refresh();
    CHECK(!closet.list().count);
    int index = -1;
    auto outfit = sample_outfit();
    CHECK(closet.save(outfit, index) == ToolResult::outfit_saved && index == 0 && *closet.outfit(0) == outfit);
    CHECK(closet.save(outfit, index) == ToolResult::outfit_saved && index == 1);
    CHECK(closet.list().at(1)->name() == "Lucia outfit 2" && closet.list().at(1)->character == Character::lucia);

    CHECK(closet.rename(0, "  Zebra / print ", index) == ToolResult::outfit_renamed && index == 1);
    CHECK(fs::exists(folder / "Zebra print.json") && !fs::exists(folder / "Lucia outfit.json"));
    CHECK(closet.rename(1, "ZEBRA print", index) == ToolResult::outfit_renamed && index == 1);
    CHECK(closet.rename(1, " .. ", index) == ToolResult::none && closet.list().at(1)->name() == "ZEBRA print");

    outfit.character = Character::jason;
    CHECK(closet.replace(1, outfit) == ToolResult::outfit_saved);
    put("broken.json", "{\"veyron_outfit\": 1");
    put("huge.json", std::string(largest_named_file + 1, ' '));
    closet.refresh();
    closet.refresh();
    CHECK(closet.list().count == 2 && *closet.outfit(1) == outfit);
    CHECK(closet.take_warnings().size() == 2 && fs::exists(folder / "broken.json"));

    CHECK(closet.remove(0) == ToolResult::outfit_deleted && closet.list().count == 1);
    CHECK(closet.remove(5) == ToolResult::outfit_failed && closet.replace(-1, outfit) == ToolResult::outfit_failed);
    while (closet.list().count < OutfitList::capacity)
        CHECK(closet.save(outfit, index) == ToolResult::outfit_saved);
    CHECK(closet.save(outfit, index) == ToolResult::outfits_full);
}

}

int main()
{
    folder = fs::temp_directory_path() / ("veyron-outfits-" + std::to_string(GetCurrentProcessId()));
    fs::remove_all(folder);
    test_text();
    test_folder();
    fs::remove_all(folder);
    std::puts("closet tests passed");
}
