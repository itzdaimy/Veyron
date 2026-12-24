#include "json/json.hpp"
#include "settings/profiles/library.hpp"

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

Setup wild_setup()
{
    Setup setup;
    setup.toggles = bit(Toggle::god_mode) | bit(Toggle::nitrous) | bit(Toggle::freeze_weather);
    setup.run_speed = 150;
    setup.weapons = {10, SpecialAmmo::fire};
    setup.world = {6, 25, 300, 0};
    setup.tuning = {300, 50};
    setup.drive = {DriveStyle::fast, 120};
    return setup;
}

void put(const char* name, const std::string& text)
{
    std::ofstream(folder / name, std::ios::binary) << text;
}

void test_json()
{
    const auto value = parse_json(R"( {"a":[1,true,null,"x\"y\u00e9\ud83d\ude00"],"b":{"c":"d"}} )");
    CHECK(value && value->get("b") && value->get("b")->string("c") == "d");
    const auto* list = value->get("a");
    CHECK(list && list->items.size() == 4 && list->items[1].flag && list->items[2].is(Json::Kind::null));
    CHECK(list->items[3].text == "x\"y\xC3\xA9\xF0\x9F\x98\x80");
    CHECK(!parse_json(R"({"a":1} x)") && !parse_json(R"({"a":})") && !parse_json("\"\\ud83d\"") &&
          !parse_json("{\"a\":\"line\nbreak\"}"));
    CHECK(!parse_json(std::string(40, '[') + std::string(40, ']')));
    CHECK(parse_json(std::string(20, '[') + std::string(20, ']')));
}

void test_text()
{
    Profile profile;
    profile.rename("Chaos");
    profile.setup = wild_setup();
    const auto text = write_profile(profile);
    CHECK(text.find("\"toggles\": [\"god_mode\", \"nitrous\", \"freeze_weather\"]") != std::string::npos);
    auto read = read_profile(text);
    CHECK(read && read->name() == "Chaos" && read->setup == profile.setup);
    CHECK(read_profile("\xEF\xBB\xBF" + text));

    CHECK(!read_profile("") && !read_profile("[]") && !read_profile("{\"name\": \"Chaos\"}"));
    CHECK(!read_profile("{\"veyron_profile\": 1, \"name\": \"" + std::string(largest_named_file, 'a') + "\"}"));
    read = read_profile(R"({"veyron_profile": 2, "name": "..\\..\\evil/<script>", "toggles": ["god_mode", 5, "future"],
                           "run_speed": 9999, "damage": "10", "wind": -2, "traffic": 1e9, "top_speed": [50],
                           "drive_style": 7, "loadout1": "5875B5DC", "scale": 125})");
    CHECK(read && read->name() == "evilscript" && read->setup == (Setup{.toggles = bit(Toggle::god_mode)}));
    CHECK(clean_name("  a   b\t\xC3\xA9  ") == "a b" && clean_name(std::string(60, 'x')).size() == longest_name);
}

void test_library()
{
    ProfileLibrary library(folder);
    library.refresh();
    CHECK(library.list().count == 0 && !fs::exists(folder));
    int index = -1;
    CHECK(library.add("Chaos", wild_setup(), index) == ToolResult::profile_saved && index == 0);
    CHECK(fs::exists(folder / "Chaos.json"));
    CHECK(library.add("chaos", {}, index) == ToolResult::profile_saved);
    CHECK(library.list().at(index)->name() == "chaos 2" && library.list().at(0)->setup == wild_setup());
    CHECK(library.add("", {}, index) == ToolResult::profile_saved && library.list().at(index)->name() == "Profile 1");
    CHECK(library.add("  ", {}, index) == ToolResult::profile_saved && library.list().at(index)->name() == "Profile 2");
    CHECK(library.add("NUL", {}, index) == ToolResult::profile_saved && library.list().at(index)->name() == "NUL");
    CHECK(library.file(index).filename() == "Profile NUL.json");
    const std::string longest(longest_name, 'z');
    CHECK(library.add(longest, {}, index) == ToolResult::profile_saved);
    CHECK(library.add(longest, {}, index) == ToolResult::profile_saved);
    CHECK(library.list().at(index)->name() == std::string(longest_name - 2, 'z') + " 2");

    CHECK(library.overwrite(0, {}) == ToolResult::profile_saved);
    library.refresh();
    CHECK(library.list().at(0)->name() == "Chaos" && library.list().at(0)->setup == Setup{});
    const auto removed = library.file(0);
    CHECK(library.remove(0) == ToolResult::profile_deleted && !fs::exists(removed));
    CHECK(library.list().count == 6 && library.list().at(0)->name() == "chaos 2");
    CHECK(library.remove(6) == ToolResult::profile_failed && library.remove(-1) == ToolResult::profile_failed);
    CHECK(library.overwrite(9, {}) == ToolResult::profile_failed && library.file(9).empty());
    fs::remove(library.file(0));
    CHECK(library.remove(0) == ToolResult::profile_failed);
    CHECK(library.take_warnings().empty());
    fs::remove_all(folder);
}

void test_shared_files()
{
    fs::create_directories(folder / "folder.json");
    put("broken.json", "{\"veyron_profile\": 1,");
    put("huge.json", std::string(largest_named_file + 1, ' '));
    put("notes.txt", "{\"veyron_profile\": 1}");
    put("a.json", "{\"veyron_profile\": 1, \"name\": \"Same\"}");
    put("b.json", "{\"veyron_profile\": 1, \"name\": \"same\"}");
    put("From a friend.json", "{\"veyron_profile\": 1}");
    ProfileLibrary library(folder);
    library.refresh();
    CHECK(library.list().count == 3 && library.list().at(0)->name() == "From a friend");
    CHECK(library.list().at(1)->name() == "Same" && library.list().at(2)->name() == "same 2");
    const auto warnings = library.take_warnings();
    CHECK(warnings.size() == 2 && warnings[0].find("broken.json") != std::string::npos);
    library.refresh();
    CHECK(library.take_warnings().empty() && fs::exists(folder / "broken.json"));

    for (int i = 0; i < 25; ++i)
        put(("many " + std::to_string(i) + ".json").c_str(), "{\"veyron_profile\": 1}");
    library.refresh();
    int index = 0;
    CHECK(library.list().count == ProfileList::capacity);
    CHECK(library.add("One more", {}, index) == ToolResult::profiles_full && !fs::exists(folder / "One more.json"));
    fs::remove_all(folder);

    std::ofstream(folder) << "a file where the folder should be";
    ProfileLibrary blocked(folder);
    CHECK(blocked.add("Chaos", {}, index) == ToolResult::profile_failed);
    fs::remove(folder);
    ProfileLibrary nowhere;
    nowhere.refresh();
    CHECK(nowhere.add("Chaos", {}, index) == ToolResult::profile_failed);
}

}

namespace veyron {
fs::path settings_path() { return {}; }
bool uses_miles() noexcept { return false; }
}

int main()
{
    folder = fs::temp_directory_path() / ("Veyron-profiles-" + std::to_string(GetCurrentProcessId())) / "profiles";
    test_json();
    test_text();
    test_library();
    test_shared_files();
    fs::remove_all(folder.parent_path());
    std::puts("profile tests passed");
}
