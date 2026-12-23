#include "screens/screen.hpp"

#include "menu/pages/pages.hpp"

#include <cstdio>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace screens;

const std::filesystem::path output = "menu-images";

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

Menu sample_menu()
{
    Menu menu;
    menu.balance = 112'345;
    menu.dirt = 4;
    for (const auto model : {"banshee", "akane"}) {
        menu.preferences.favorites.add(catalog::find_model(model));
        menu.preferences.recent.push_front(catalog::find_model(model));
    }
    menu.preferences.loadouts[0] = presets[0].loadout;
    menu.preferences.plate = clean_plate("VEYRON");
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

std::vector<std::string> save_images(const Menu& menu, const std::filesystem::path& folder)
{
    const int rows = menu.rows();
    const int count = (rows + Navigator::window - 1) / Navigator::window;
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
        const auto image = draw_screen(1920, 1080, shown, false, false).image;
        check(image->Save((folder / images.back()).c_str(), &png) == Ok, "A menu image could not be saved");
    }
    return images;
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
    case PageKind::plate_text: return "";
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
    const auto images = save_images(menu, folder);
    std::vector<Link> links;
    for (int row = 0; row < menu.rows() && !menu.typing(); ++row) {
        auto next = menu;
        next.navigator.select(row, menu.rows());
        if (next.selected().kind != RowKind::link)
            continue;
        next.handle(Action::select);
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
    GdiplusShutdown(token);
}
