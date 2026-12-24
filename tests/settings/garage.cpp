#include "settings/garage/garage.hpp"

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

SavedCar sample_car()
{
    SavedCar car;
    car.vehicle = catalog::find_model("banshee");
    car.plate = clean_plate("VICE6");
    car.dirt = 3;
    car.stance = {-40, 20, -5, 0, 100, -60};
    for (std::uint32_t slot = 1; slot <= PartSet::capacity; ++slot)
        car.parts.add({slot * 0x01010101, slot % 4 ? slot * 0x00F0F0F1 : 0});
    return car;
}

void put(const char* name, const std::string& text)
{
    std::ofstream(folder / name, std::ios::binary) << text;
}

void test_text()
{
    const auto car = sample_car();
    const auto text = write_car("Weekend car", car);
    CHECK(car.parts.count == PartSet::capacity && text.size() < largest_named_file);
    const auto read = read_car(text);
    CHECK(read && read->name == "Weekend car" && read->car == car);
    CHECK(read_car(write_car("", {.vehicle = car.vehicle}))->car == SavedCar{.vehicle = car.vehicle});

    CHECK(!read_car("") && !read_car("{}") && !read_car(R"({"veyron_profile": 1, "model": "banshee"})"));
    CHECK(!read_car(R"({"veyron_car": 1, "model": "../banshee"})") && !read_car(R"({"veyron_car": 1})"));
    const auto odd = read_car(R"({"veyron_car": 1, "model": "banshee", "name": "..\\..\\x/y", "plate": "a-b\"c",
        "dirt": 99, "front_height": -99999, "rear_camber": 5000, "front_width": "x",
        "parts": {"zz": "1", "0": "5", "AB": 7, "AC": "12345678901", "AD": "none", "AD": "9", "AE": "F"}})");
    CHECK(odd && odd->name == "xy" && odd->car.plate.view() == "ABC" && odd->car.dirt == unknown_dirt);
    CHECK(odd->car.stance.front_height == -120 && odd->car.stance.rear_camber == 8 && !odd->car.stance.front_width);
    CHECK(odd->car.parts.count == 2 && odd->car.parts.in(0xAD) == 0u && odd->car.parts.in(0xAE) == 0xFu);
}

void test_folder()
{
    Garage garage(folder);
    garage.refresh();
    CHECK(!garage.list().count);
    int index = -1;
    const auto car = sample_car();
    CHECK(garage.park(car, index) == ToolResult::car_saved && index == 0 && *garage.car(0) == car);
    CHECK(garage.park(car, index) == ToolResult::car_saved && index == 1);
    const std::string name(garage.list().at(0)->name());
    CHECK(garage.list().at(1)->name() == name + " 2" && garage.list().at(1)->plate.view() == "VICE6");

    CHECK(garage.rename(1, "  Zebra / car ", index) == ToolResult::car_renamed && index == 1);
    CHECK(garage.list().at(1)->name() == "Zebra car" && fs::exists(folder / "Zebra car.json"));
    CHECK(garage.rename(0, "zebra CAR", index) == ToolResult::car_renamed && garage.list().count == 2);
    CHECK(garage.list().at(index)->name() == "zebra CAR 2" && !fs::exists(folder / (name + ".json")));
    CHECK(garage.rename(0, "ZEBRA car", index) == ToolResult::car_renamed && garage.list().at(0)->name() == "ZEBRA car");
    CHECK(garage.rename(0, " .. ", index) == ToolResult::none && garage.list().at(0)->name() == "ZEBRA car");
    CHECK(garage.rename(0, "con", index) == ToolResult::car_renamed && fs::exists(folder / "Car con.json"));

    auto changed = car;
    changed.plate = {};
    CHECK(garage.replace(index, changed) == ToolResult::car_saved && *garage.car(index) == changed);
    garage.refresh();
    CHECK(*garage.car(index) == changed && garage.take_warnings().empty());

    put("broken.json", "{\"veyron_car\": 1");
    put("huge.json", std::string(largest_named_file + 1, ' '));
    garage.refresh();
    garage.refresh();
    CHECK(garage.list().count == 2 && garage.take_warnings().size() == 2 && fs::exists(folder / "broken.json"));

    CHECK(garage.remove(0) == ToolResult::car_deleted && garage.list().count == 1);
    CHECK(garage.remove(5) == ToolResult::car_failed && garage.replace(-1, car) == ToolResult::car_failed);
    while (garage.list().count < GarageList::capacity)
        CHECK(garage.park(car, index) == ToolResult::car_saved);
    CHECK(garage.park(car, index) == ToolResult::cars_full);
}

}

int main()
{
    folder = fs::temp_directory_path() / ("veyron-garage-" + std::to_string(GetCurrentProcessId()));
    fs::remove_all(folder);
    test_text();
    test_folder();
    fs::remove_all(folder);
    std::puts("garage tests passed");
}
