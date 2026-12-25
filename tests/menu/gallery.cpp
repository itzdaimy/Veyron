#include "screens/screen.hpp"

#include "menu/pages/pages.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

using namespace screens;

const std::filesystem::path output = "menu-images";

struct Picture {
    Menu menu;
    std::filesystem::path file;
};

std::vector<Picture> pictures;

struct Link {
    std::string title;
    std::string folder;
};

std::string folder_name(std::string_view title)
{
    std::string name;
    for (const char letter : title) {
        if (letter >= 'A' && letter <= 'Z')
            name += static_cast<char>(letter - 'A' + 'a');
        else if ((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9'))
            name += letter;
        else if (!name.empty() && name.back() != '-')
            name += '-';
    }
    while (!name.empty() && name.back() == '-')
        name.pop_back();
    return name;
}

std::string_view title_of(const Menu& menu)
{
    return pages::view(menu, menu.page()).title;
}

void fill_shelf(PartShelf& shelf)
{
    shelf.in_car = true;
    const auto known = parts::slots();
    for (std::size_t i = 0; i < known.size(); ++i) {
        const auto group = known[i].group;
        if (group == parts::Group::police || shelf.in_group(group) == 6)
            continue;
        shelf.slots[shelf.count++] = {static_cast<std::uint8_t>(i), static_cast<std::uint16_t>(3 + i % 5)};
    }
    for (const std::uint32_t part : {0x53E6424Cu, 0x07F9D4C4u, 0x6B120B79u, 0x11111111u, 0xBFC19E41u})
        shelf.choices.add(part);
    shelf.fitted = 0x07F9D4C4;
}

Menu sample_menu()
{
    Menu menu;
    menu.balance = 112'345;
    menu.dirt = 4;
    menu.guards = 2;
    menu.preferences.guards.kind = GuardKind::valentinas;
    menu.current_temper = Temper::hardened;
    menu.set_here({-820, 960});
    for (const auto model : {"banshee", "akane"}) {
        menu.preferences.favorites.add(catalog::find_model(model));
        menu.preferences.recent.push_front(catalog::find_model(model));
    }
    menu.preferences.loadouts[0] = presets[0].loadout;
    menu.preferences.plate = clean_plate("VEYRON");
    menu.paint.car = {{PaintColor{200, 20, 20}, PaintColor{12, 12, 14}, PaintColor{190, 145, 55}}, {true, true, true}, true};
    menu.stance = {-40, -40, -2, -2, 10, 10};
    fill_shelf(menu.shelf);
    menu.garage.count = 2;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& car = menu.garage.cars[i];
        std::string_view(i ? "Weekend car" : "Banshee").copy(car.label.data(), longest_name);
        car.vehicle = catalog::find_model(i ? "akane" : "banshee");
        car.plate = clean_plate(i ? "VICE6" : "VEYRON");
    }
    menu.outfits.count = 2;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& outfit = menu.outfits.outfits[i];
        std::string_view(i ? "Heist" : "Beach day").copy(outfit.label.data(), longest_name);
        outfit.character = i ? Character::jason : Character::lucia;
    }
    menu.locations.count = 2;
    for (std::size_t i = 0; i < 2; ++i) {
        auto& location = menu.locations.locations[i];
        std::string_view(i ? "Rooftop" : "Fishing spot").copy(location.label.data(), longest_name);
        location.spot = {i ? 420.f : -3100.f, 250.f};
    }
    menu.profiles.count = 2;
    menu.profiles.profiles[0].rename("Chaos");
    menu.profiles.profiles[0].setup.toggles = bit(Toggle::god_mode);
    menu.profiles.profiles[1].rename("Everyday");
    update::Status newer;
    newer.stage = update::Stage::available;
    newer.installable = true;
    newer.latest = {1, 0, 0};
    std::snprintf(newer.title.data(), newer.title.size(), "Veyron 1.0.0");
    std::snprintf(newer.version.data(), newer.version.size(), "1.0.0");
    std::snprintf(newer.current.data(), newer.current.size(), "you have %s", VEYRON_VERSION);
    std::snprintf(newer.notes.data(), newer.notes.size(), "The first line of the changelog");
    menu.set_update(newer);
    return menu;
}

std::vector<std::string> plan_images(const Menu& menu, const std::filesystem::path& folder)
{
    const int rows = menu.rows();
    const int screens = (rows + Navigator::window - 1) / Navigator::window;
    const int count = menu.page().kind == PageKind::place_list ? std::min(screens, 2) : screens;
    const auto name = folder_name(title_of(menu));
    std::vector<std::string> images;
    for (int i = 0; i < count; ++i) {
        auto shown = menu;
        if (i > 0) {
            const int first = i * Navigator::window;
            shown.navigator.select(first + Navigator::window - 1, rows);
            shown.navigator.select(first, rows);
        }
        images.push_back(count == 1 ? name + ".png"
                         : count < 10 ? std::format("{}-{}.png", name, i + 1)
                                      : std::format("{}-{:02}.png", name, i + 1));
        pictures.push_back({shown, folder / images.back()});
    }
    return images;
}

void save_pictures()
{
    std::atomic<std::size_t> next{0};
    const auto work = [&] {
        for (auto i = next++; i < pictures.size(); i = next++) {
            const auto image = draw_screen(1920, 1080, pictures[i].menu, false, false).image;
            check(image->Save(pictures[i].file.c_str(), &png) == Ok, "A menu image could not be saved");
        }
    };
    std::vector<std::jthread> workers;
    for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 6u); ++i)
        workers.emplace_back(work);
}

void write_index(const std::filesystem::path& folder, std::string_view title, const std::vector<std::string>& images,
                 const std::vector<Link>& links)
{
    std::ofstream index(folder / "README.md", std::ios::binary);
    if (folder == output)
        index << "# Veyron menu\n\nEvery page of the menu, one folder per page. "
                 "GitHub Actions makes these images again when the code on `main` changes.\n";
    else
        index << "# " << title << "\n\n[Back](..)\n";
    if (!links.empty())
        index << '\n';
    for (const auto& link : links)
        index << "- [" << link.title << "](" << link.folder << ")\n";
    index << '\n';
    for (const auto& image : images)
        index << "![" << title << "](" << image << ")\n";
    check(index.good(), "An index could not be written");
}

std::string_view example(PageKind page)
{
    switch (page) {
    case PageKind::menu_search: return "car";
    case PageKind::search: return "gro";
    case PageKind::animation_search: return "phone selfie";
    case PageKind::place_search: return "pizza";
    case PageKind::plate_text:
    case PageKind::car_name:
    case PageKind::outfit_name:
    case PageKind::location_name: return "";
    default: return "Chaos";
    }
}

void type_example(Menu& menu)
{
    for (const char letter : example(menu.page().kind))
        menu.type(letter);
}

void save_page(const Menu& menu, const std::filesystem::path& folder)
{
    check(std::filesystem::create_directory(folder), "Two menu pages want the same folder");
    const auto images = plan_images(menu, folder);
    std::vector<Link> links;
    for (int row = 0; row < menu.rows() && !menu.typing(); ++row) {
        auto next = menu;
        next.navigator.select(row, menu.rows());
        if (next.selected().kind != RowKind::link)
            continue;
        next.handle(Action::select);
        if (next.page().kind == PageKind::part_slot)
            next.shelf.open = next.page().argument;
        check(next.navigator.levels_open() == menu.navigator.levels_open() + 1, "A menu page did not open");
        if (next.typing())
            type_example(next);
        const auto title = title_of(next);
        links.push_back({std::string(title), folder_name(title)});
        save_page(next, folder / links.back().folder);
    }
    write_index(folder, title_of(menu), images, links);
}

}

int main()
{
    GdiplusStartupInput input;
    ULONG_PTR token{};
    check(GdiplusStartup(&token, &input, nullptr) == Ok, "GDI+ failed to start");
    std::filesystem::remove_all(output);
    save_page(sample_menu(), output);
    save_pictures();
    GdiplusShutdown(token);
}
