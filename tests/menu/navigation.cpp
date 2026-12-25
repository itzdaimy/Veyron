#include "menu/menu.hpp"
#include "menu/pages/pages.hpp"

#include <cstdio>
#include <cstdlib>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

namespace {

using namespace veyron;

void go(Menu& menu, int row)
{
    while (menu.row() != row)
        menu.handle(menu.row() < row ? Action::down : Action::up);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
}

void go(Menu& menu, std::string_view label)
{
    for (int i = 0; i < menu.rows() && menu.selected().label != label; ++i)
        menu.handle(Action::down);
    CHECK(menu.selected().label == label);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
}

void test_tree()
{
    Menu menu;
    CHECK(menu.page().kind == PageKind::home && menu.rows() == 11 && menu.selected().label == "Player");
    CHECK(menu.handle(Action::back).kind == Command::Kind::close);
    menu.handle(Action::up);
    CHECK(menu.selected().target.kind == PageKind::menu_search);
    menu.handle(Action::up);
    CHECK(menu.row() == 10 && menu.handle(Action::select).kind == Command::Kind::close);
    menu.home();
    go(menu, "Vehicle");
    CHECK(menu.page().kind == PageKind::vehicle && menu.selected().label == "Spawn vehicle");
    go(menu, "Spawn vehicle");
    CHECK(menu.page().kind == PageKind::spawn && menu.rows() == 5);
    go(menu, 3);
    CHECK(menu.page().kind == PageKind::classes && menu.rows() == 25);
    go(menu, 1);
    CHECK(menu.page() == (PageId{PageKind::class_cars, 1}) && menu.rows() == 30);
    CHECK(pages::view(menu, menu.page()).title == "Sports" && menu.navigator.levels_open() == 5);
    CHECK(menu.car_list() && menu.selected().kind == RowKind::car);

    menu.handle(Action::right);
    CHECK(menu.row() == 4 && menu.navigator.first() == 1);
    for (int i = 0; i < 10; ++i)
        menu.handle(Action::right);
    CHECK(menu.row() == 29 && menu.navigator.first() == 26);
    menu.handle(Action::down);
    CHECK(menu.row() == 0 && menu.navigator.first() == 0);
    menu.handle(Action::left);
    CHECK(menu.row() == 0);
    menu.handle(Action::up);
    CHECK(menu.row() == 29);

    const auto car = menu.selected();
    const auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::spawn && command.vehicle == car.vehicle);
    CHECK(catalog::vehicle(car.vehicle)->type == 1);

    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::classes && menu.row() == 1);
    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::spawn && menu.row() == 3);
    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::vehicle && menu.row() == 0);
    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::home && menu.row() == 3);
}

void test_favorites()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Spawn vehicle");
    go(menu, 3);
    go(menu, 0);
    const auto first = menu.selected().vehicle;
    menu.handle(Action::pin);
    CHECK(menu.result == ToolResult::pinned && menu.selected().pinned);
    menu.handle(Action::down);
    CHECK(menu.result == ToolResult::none);
    const auto second = menu.selected().vehicle;
    menu.handle(Action::pin);
    CHECK(menu.preferences.favorites.count == 2 && menu.preferences.favorites[1] == second);
    menu.handle(Action::back);
    menu.handle(Action::back);
    go(menu, 1);
    CHECK(menu.page().kind == PageKind::favorites && menu.rows() == 2 && menu.selected().vehicle == first);
    menu.handle(Action::down);
    menu.handle(Action::pin);
    CHECK(menu.result == ToolResult::unpinned && menu.rows() == 1 && menu.row() == 0);
    menu.handle(Action::pin);
    CHECK(menu.rows() == 1 && menu.selected().kind == RowKind::info);
    menu.handle(Action::pin);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.preferences.favorites.count == 0);
    menu.handle(Action::back);
    go(menu, 2);
    CHECK(menu.page().kind == PageKind::recent && menu.selected().kind == RowKind::info);
    menu.preferences.recent.push_front(first);
    CHECK(menu.rows() == 1 && menu.selected().vehicle == first);
    CHECK(menu.handle(Action::select).kind == Command::Kind::spawn);
}

void test_search()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Spawn vehicle");
    menu.prompts = Prompts::playstation;
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::spawn && menu.result == ToolResult::needs_keyboard);
    menu.prompts = Prompts::keyboard;
    go(menu, 0);
    CHECK(menu.typing() && menu.rows() == 1 && menu.selected().kind == RowKind::field);
    for (const char letter : std::string_view("gro"))
        menu.type(letter);
    CHECK(menu.search.query() == "gro" && menu.rows() == 6 && menu.row() == 1);
    CHECK(menu.selected().kind == RowKind::car && !menu.selected().detail.empty());
    CHECK(menu.handle(Action::select).kind == Command::Kind::spawn);
    menu.type('\b');
    CHECK(menu.search.query() == "gr" && menu.typing());
    menu.type(erase_only);
    menu.type(erase_only);
    menu.type(erase_only);
    CHECK(menu.search.query().empty() && menu.typing() && menu.rows() == 1 && menu.row() == 0);
    menu.type('x');
    menu.type('q');
    CHECK(menu.rows() == 1 && menu.row() == 0);
    for (int i = 0; i < 40; ++i)
        menu.type('a');
    CHECK(menu.search.query().size() == catalog::max_query && menu.search.query().starts_with("xqa"));
    for (int i = 0; i < 40; ++i)
        menu.type(erase_only);
    menu.type('\b');
    CHECK(menu.page().kind == PageKind::spawn && menu.row() == 0);
    menu.type('x');
    CHECK(menu.page().kind == PageKind::spawn);
}

void test_options_and_settings()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Spawn vehicle");
    go(menu, 4);
    CHECK(menu.page().kind == PageKind::spawn_options && menu.rows() == 4);
    for (int i = 0; i < 4; ++i) {
        CHECK(menu.selected().on);
        menu.handle(Action::select);
        CHECK(!menu.selected().on);
        menu.handle(Action::down);
    }
    CHECK(menu.preferences.spawn_options == 0);
    menu.preferences.favorites.add(4);
    menu.preferences.recent.push_front(5);
    menu.preferences.toggles = bit(Toggle::god_mode);
    menu.preferences.scale = 120;
    menu.home();
    go(menu, "Settings");
    CHECK(menu.rows() == 6 && menu.preferences.photos && menu.preferences.updates);
    go(menu, 3);
    CHECK(!menu.preferences.photos && !menu.selected().on && menu.selected().setting == Setting::photos);
    go(menu, 4);
    CHECK(!menu.preferences.updates && menu.selected().setting == Setting::updates);
    menu.preferences.skip_update = {0, 5, 0};
    go(menu, 5);
    CHECK(menu.preferences.photos && menu.preferences.updates && menu.preferences.skip_update.empty());
    CHECK(menu.preferences.spawn_options == default_spawn_options && menu.preferences.scale == 100);
    CHECK(menu.preferences.favorites.count == 1 && menu.preferences.recent.count == 1);
    CHECK(menu.preferences.toggles == bit(Toggle::god_mode));
    menu.home();
    go(menu, "Settings");
    menu.handle(Action::select);
    CHECK(menu.preferences.scale == 105);
    menu.preferences.scale = 125;
    menu.handle(Action::right);
    CHECK(menu.preferences.scale == 125);
    menu.handle(Action::select);
    CHECK(menu.preferences.scale == 80);
}

update::Status sample_update(update::Stage stage)
{
    update::Status status;
    status.stage = stage;
    status.installable = true;
    status.latest = {0, 5, 0};
    std::snprintf(status.title.data(), status.title.size(), "Veyron 0.5.0");
    std::snprintf(status.version.data(), status.version.size(), "0.5.0");
    std::snprintf(status.current.data(), status.current.size(), "you have 0.4.3");
    std::snprintf(status.notes.data(), status.notes.size(), "Vehicle photos next to car lists");
    return status;
}

void test_update()
{
    Menu menu;
    menu.opened();
    CHECK(menu.page().kind == PageKind::home);
    go(menu, "Settings");
    CHECK(menu.rows() == 6);

    auto status = sample_update(update::Stage::available);
    status.serial = 1;
    menu.set_update(status);
    CHECK(menu.rows() == 7 && menu.page().kind == PageKind::settings);
    menu.opened();
    CHECK(menu.page().kind == PageKind::update && menu.row() == 1 && menu.rows() == 4);
    CHECK(menu.selected().update == UpdateChoice::install && menu.selected().note == "Vehicle photos next to car lists");
    CHECK(pages::row(menu, menu.page(), 0).kind == RowKind::info);
    CHECK(menu.handle(Action::back).kind == Command::Kind::none && menu.page().kind == PageKind::home);
    menu.opened();
    CHECK(menu.page().kind == PageKind::home);

    go(menu, "Settings");
    const auto link = menu.selected();
    CHECK(link.kind == RowKind::link && link.target.kind == PageKind::update && link.shown_value() == "0.5.0");
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::update && menu.row() == 1 && menu.navigator.levels_open() == 3);
    CHECK(menu.handle(Action::select).kind == Command::Kind::update && menu.result == ToolResult::downloading);

    status.stage = update::Stage::downloading;
    status.progress = 40;
    status.serial = 2;
    menu.set_update(status);
    CHECK(menu.downloading() && menu.result == ToolResult::downloading && menu.progress == 40);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    CHECK(menu.handle(Action::back).kind == Command::Kind::cancel_update && menu.page().kind == PageKind::update);

    status.stage = update::Stage::available;
    status.problem = update::Problem::cancelled;
    status.progress = 0;
    status.serial = 3;
    menu.set_update(status);
    CHECK(!menu.downloading() && menu.result == ToolResult::update_cancelled);
    menu.handle(Action::down);
    menu.handle(Action::down);
    CHECK(menu.selected().update == UpdateChoice::skip);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    CHECK(menu.page().kind == PageKind::settings && menu.preferences.skip_update == (update::Version{0, 5, 0}));

    Menu failing;
    auto broken = sample_update(update::Stage::available);
    broken.problem = update::Problem::failed;
    failing.set_update(broken);
    failing.opened();
    CHECK(failing.handle(Action::select).kind == Command::Kind::update);
    failing.set_update(broken);
    CHECK(failing.result == ToolResult::update_failed);
    broken.installable = false;
    failing.set_update(broken);
    CHECK(failing.selected().update == UpdateChoice::copy_link);
    CHECK(failing.handle(Action::select).kind == Command::Kind::copy_link && failing.rows() == 4);

    Menu skipped;
    skipped.preferences.skip_update = {0, 5, 0};
    skipped.set_update(status);
    skipped.opened();
    CHECK(skipped.page().kind == PageKind::home);
    Menu off;
    off.preferences.updates = false;
    off.set_update(status);
    off.opened();
    CHECK(off.page().kind == PageKind::home);

    Menu installing;
    installing.set_update(sample_update(update::Stage::available));
    installing.opened();
    installing.handle(Action::select);
    auto done = sample_update(update::Stage::downloading);
    installing.set_update(done);
    done.stage = update::Stage::installed;
    done.progress = 100;
    installing.set_update(done);
    CHECK(installing.rows() == 1 && installing.row() == 0 && installing.result == ToolResult::update_installed);
    CHECK(installing.selected().update == UpdateChoice::later);
    CHECK(installing.handle(Action::select).kind == Command::Kind::none && installing.page().kind == PageKind::home);
    go(installing, "Settings");
    CHECK(installing.selected().shown_value() == "Restart");
}

void test_weapons_and_world()
{
    Menu menu;
    go(menu, 2);
    CHECK(menu.page().kind == PageKind::weapons && menu.rows() == 8);
    go(menu, 4);
    CHECK(menu.enabled(Toggle::no_reload) && menu.selected().on);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::refill_ammo);
    menu.handle(Action::down);
    menu.handle(Action::left);
    CHECK(menu.preferences.weapons.damage == 1);
    menu.handle(Action::right);
    menu.handle(Action::right);
    CHECK(menu.preferences.weapons.damage == 5 && menu.selected().shown_value() == "5x");
    menu.handle(Action::down);
    menu.handle(Action::select);
    CHECK(menu.selected().shown_value() == "Explosive");
    menu.handle(Action::select);
    menu.handle(Action::select);
    CHECK(menu.preferences.weapons.ammo == SpecialAmmo::off);
    menu.handle(Action::back);

    go(menu, "World");
    CHECK(menu.page().kind == PageKind::world && menu.rows() == 9);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "Snow");
    const auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::set_weather && command.choice == 11);
    for (int i = 0; i < 3; ++i)
        menu.handle(Action::down);
    CHECK(menu.selected().shown_value() == "Off");
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "75%" && menu.preferences.world.speed == 75);
    menu.handle(Action::down);
    CHECK(menu.selected().shown_value() == "Normal");
    menu.handle(Action::left);
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "0.25x" && menu.preferences.world.traffic == 25);
    menu.home();
    go(menu, "Settings");
    go(menu, 5);
    CHECK(menu.preferences.weapons.damage == 5 && menu.preferences.world.traffic == 25);
}

void test_arsenal()
{
    Menu menu;
    go(menu, 2);
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::loadouts && menu.rows() == 3 && menu.selected().shown_value() == "Mine 1");
    menu.handle(Action::right);
    menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::get_loadout && command.choice == 1);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::save_loadout && command.choice == 1);
    menu.preferences.loadouts[1] = {0x5875B5DC, 0x5DD5E66D};
    CHECK(menu.rows() == 5 && pages::row(menu, menu.page(), 4).label == "Kozlov KZ-59");
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    menu.handle(Action::down);
    menu.handle(Action::down);
    menu.handle(Action::right);
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "Assault" && menu.rows() == 8);
    CHECK(pages::row(menu, menu.page(), 2).kind == RowKind::info);
    for (int i = 0; i < 4; ++i)
        menu.handle(Action::right);
    CHECK(menu.loadout == 0);
    menu.handle(Action::back);

    go(menu, 1);
    CHECK(menu.page().kind == PageKind::weapon_kinds && menu.rows() == 8);
    go(menu, 4);
    CHECK(menu.rows() == 11 && pages::view(menu, menu.page()).title == "Rifles");
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::give_weapon && command.weapon == 0x298D4E30);
    menu.handle(Action::back);
    menu.handle(Action::back);
    go(menu, 2);
    CHECK(menu.page().kind == PageKind::gear && menu.rows() == 6);
    CHECK(menu.handle(Action::select).tool == Tool::give_weapon);
    menu.handle(Action::up);
    CHECK(menu.handle(Action::select).tool == Tool::fill_all_ammo);
    menu.handle(Action::up);
    CHECK(menu.handle(Action::select).tool == Tool::armor);
}

void test_paint()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Customize");
    menu.parts_problem = ToolResult::needs_known_build;
    go(menu, "Paint");
    CHECK(menu.page().kind == PageKind::customize && menu.result == ToolResult::needs_known_build);
    menu.parts_problem = ToolResult::none;
    go(menu, "Paint");
    CHECK(menu.rows() == 5 && menu.selected().shown_value() == "-");
    menu.paint.car.colors[0] = {190, 25, 25};
    menu.paint.car.known[0] = true;
    CHECK(menu.selected().shown_value() == "#BE1919");
    auto command = menu.handle(Action::right);
    CHECK(command.tool == Tool::set_paint && command.choice == 0 && menu.selected().shown_value() == "Red");
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "Dark red" && menu.paint.car.colors[0] == (PaintColor{95, 12, 18}));
    menu.handle(Action::down);
    CHECK(menu.handle(Action::right).choice == 1 && menu.selected().shown_value() == "Black");
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "Brown");

    go(menu, "Mix a color");
    CHECK(menu.rows() == 4 && menu.selected().shown_value() == "Primary");
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "Secondary");
    menu.handle(Action::down);
    command = menu.handle(Action::right);
    CHECK(command.tool == Tool::set_paint && command.choice == 1 && menu.selected().shown_value() == "97");
    CHECK(menu.paint.car.colors[1] == (PaintColor{97, 56, 34}));
    menu.handle(Action::back);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::original_paint);
}

void test_parts()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Customize");
    go(menu, "Parts");
    CHECK(menu.rows() == 9 && menu.handle(Action::select).tool == Tool::full_upgrade);
    go(menu, "Body");
    CHECK(menu.rows() == 1 && menu.selected().label == "Get in a car first");

    PartShelf shelf;
    const auto known = parts::slots();
    const auto find = [&](std::string_view name) {
        const auto slot = std::find_if(known.begin(), known.end(), [&](const auto& entry) { return entry.name == name; });
        return static_cast<std::uint8_t>(slot - known.begin());
    };
    shelf.in_car = true;
    shelf.slots[0] = {find("Engine"), 4};
    shelf.slots[1] = {find("Hood"), 1};
    shelf.slots[2] = {find("Spoiler"), 3};
    shelf.count = 3;
    menu.set_shelf(shelf, false);
    CHECK(menu.rows() == 2 && menu.selected().label == "Hood" && menu.selected().shown_value() == "1 part");
    go(menu, "Spoiler");
    shelf.open = find("Spoiler");
    for (const std::uint32_t part : {0x53E6424Cu, 0x11111111u, 0x22222222u})
        shelf.choices.add(part);
    shelf.fitted = 0x11111111;
    menu.set_shelf(shelf, true);
    CHECK(menu.rows() == 4 && menu.navigator.levels_open() == 6 && menu.row() == 2);
    CHECK(menu.selected().label == "Spoiler" && menu.selected().number == 2 && menu.selected().shown_value() == "On");
    menu.handle(Action::up);
    CHECK(menu.selected().label == "Race Wing" && menu.selected().shown_value().empty());
    auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::fit_part && command.part == 0x53E6424C && command.slot == shelf.open);
    menu.handle(Action::up);
    command = menu.handle(Action::select);
    CHECK(menu.selected().label == "Factory" && command.tool == Tool::fit_part && !command.part);
}

void test_stance()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Customize");
    go(menu, "Stance");
    CHECK(menu.rows() == 7 && menu.selected().shown_value() == "Stock");
    CHECK(menu.handle(Action::left).tool == Tool::set_stance && menu.selected().shown_value() == "Lifted");
    menu.handle(Action::down);
    CHECK(menu.selected().shown_value() == "+90 mm");
    for (int i = 0; i < 5; ++i)
        menu.handle(Action::right);
    CHECK(menu.stance.front_height == 120);
    while (menu.selected().label != "Rear camber")
        menu.handle(Action::down);
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "+1\xC2\xB0");
    menu.home();
    go(menu, "Vehicle");
    go(menu, "Customize");
    go(menu, "Stance");
    CHECK(menu.selected().shown_value() == "Custom");
    menu.handle(Action::select);
    CHECK(menu.stance == Stance{});
}

void test_garage()
{
    Menu menu;
    menu.handle(Action::down);
    while (menu.selected().label != "Vehicle")
        menu.handle(Action::down);
    menu.handle(Action::select);
    while (menu.selected().label != "My garage")
        menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::garage && command.garage == GarageAction::refresh && menu.rows() == 2);
    CHECK(menu.handle(Action::select).garage == GarageAction::park);

    GarageList list;
    list.count = 2;
    for (int i = 0; i < 2; ++i) {
        auto& car = list.cars[static_cast<std::size_t>(i)];
        std::string_view(i ? "Weekend" : "Banshee").copy(car.label.data(), longest_name);
        car.vehicle = catalog::find_model("banshee");
        car.plate = clean_plate("VICE6");
    }
    menu.set_garage(list, ToolResult::car_saved, 1);
    CHECK(menu.rows() == 3 && menu.selected().label == "Weekend" && menu.selected().detail == "VICE6");
    go(menu, "Weekend");
    CHECK(menu.rows() == 5 && menu.selected().vehicle == list.cars[1].vehicle);
    command = menu.handle(Action::select);
    CHECK(command.garage == GarageAction::spawn && command.choice == 1);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).garage == GarageAction::put_on);
    menu.prompts = Prompts::xbox;
    go(menu, "Rename");
    CHECK(menu.page().kind == PageKind::saved_car && menu.result == ToolResult::typing_needs_keyboard);
    menu.prompts = Prompts::keyboard;
    go(menu, "Rename");
    CHECK(menu.typing() && menu.query() == "Weekend");
    menu.type('s');
    command = menu.handle(Action::select);
    CHECK(command.garage == GarageAction::rename && command.choice == 1 && menu.query() == "Weekends");
    menu.set_garage(list, ToolResult::car_renamed, 0);
    CHECK(menu.page().kind == PageKind::garage && menu.selected().label == "Banshee");
    go(menu, "Banshee");
    while (menu.selected().label != "Delete")
        menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::confirm_delete);
    CHECK(menu.handle(Action::select).garage == GarageAction::remove);
}

void test_outfits()
{
    Menu menu;
    go(menu, "Player");
    while (menu.selected().label != "Outfits")
        menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::outfit && command.outfit == OutfitAction::refresh && menu.rows() == 3);
    CHECK(menu.handle(Action::select).outfit == OutfitAction::save);

    OutfitList list;
    list.count = 2;
    std::string_view("Beach").copy(list.outfits[0].label.data(), longest_name);
    std::string_view("Heist").copy(list.outfits[1].label.data(), longest_name);
    list.outfits[0].character = Character::lucia;
    list.outfits[1].character = Character::jason;
    menu.set_outfits(list, ToolResult::outfit_saved, 1);
    CHECK(menu.rows() == 4 && menu.selected().label == "Heist" && menu.selected().detail == "Jason");
    go(menu, "Heist");
    command = menu.handle(Action::select);
    CHECK(menu.rows() == 4 && command.outfit == OutfitAction::wear && command.choice == 1);
    menu.set_outfits(list, ToolResult::changing, -1);
    CHECK(menu.page().kind == PageKind::saved_outfit && menu.selected().label == "Wear");
    menu.prompts = Prompts::xbox;
    go(menu, "Rename");
    CHECK(menu.page().kind == PageKind::saved_outfit && menu.result == ToolResult::typing_needs_keyboard);
    menu.prompts = Prompts::keyboard;
    go(menu, "Rename");
    CHECK(menu.typing() && menu.query() == "Heist");
    menu.type('s');
    command = menu.handle(Action::select);
    CHECK(command.outfit == OutfitAction::rename && command.choice == 1 && menu.query() == "Heists");
    menu.set_outfits(list, ToolResult::outfit_renamed, 0);
    CHECK(menu.page().kind == PageKind::outfits && menu.selected().label == "Beach");
    go(menu, "Beach");
    while (menu.selected().label != "Delete")
        menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::confirm_delete);
    CHECK(menu.handle(Action::select).outfit == OutfitAction::remove);
}

void test_noclip()
{
    Menu menu;
    menu.flying = true;
    menu.open_noclip();
    CHECK(menu.page().kind == PageKind::movement && menu.selected().label == "Stop noclip");
    CHECK(menu.handle(Action::select).tool == Tool::noclip);
    menu.handle(Action::down);
    menu.handle(Action::right);
    menu.handle(Action::right);
    menu.handle(Action::right);
    CHECK(menu.preferences.noclip_speed == CameraSpeed::very_fast && menu.preferences.camera.speed == CameraSpeed::normal);
    CHECK(menu.selected().shown_value() == "Very fast");
    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::player);
}

void test_bodyguards()
{
    Menu menu;
    while (menu.selected().label != "Player")
        menu.handle(Action::down);
    menu.handle(Action::select);
    while (menu.selected().label != "Bodyguards")
        menu.handle(Action::down);
    menu.handle(Action::select);
    CHECK(menu.page().kind == PageKind::bodyguards && menu.rows() == 6);
    CHECK(menu.selected().shown_value() == "Private security" && menu.selected().note == "Nobody with you yet. Up to 7.");
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "Valentina's bodyguard");
    menu.guards = 3;
    CHECK(menu.selected().note == "3 of 7 with you." && menu.handle(Action::select).tool == Tool::hire_guard);
    CHECK(menu.preferences.guards.kind == GuardKind::valentinas);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    CHECK(menu.preferences.guards.weapon == GuardWeapon::pistol);
    menu.handle(Action::down);
    menu.handle(Action::select);
    CHECK(menu.preferences.guards.god_mode && menu.selected().on);
    for (const auto tool : {Tool::bring_guards, Tool::heal_guards, Tool::dismiss_guards}) {
        menu.handle(Action::down);
        CHECK(menu.handle(Action::select).tool == tool);
    }
}

void test_locations()
{
    Menu menu;
    go(menu, "Teleport");
    while (menu.selected().label != "Saved locations")
        menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::location && command.location == LocationAction::refresh && menu.rows() == 2);
    CHECK(menu.handle(Action::select).location == LocationAction::save);

    LocationList list;
    list.count = 2;
    std::string_view("Bank").copy(list.locations[0].label.data(), longest_name);
    std::string_view("Rooftop").copy(list.locations[1].label.data(), longest_name);
    list.locations[1].spot = {300, 400};
    menu.set_here({0, 0});
    menu.set_locations(list, ToolResult::location_saved, 1);
    CHECK(menu.rows() == 3 && menu.selected().label == "Rooftop");
    menu.preferences.speedometer.unit = SpeedUnit::kmh;
    CHECK(menu.selected().shown_value() == "500 m");
    go(menu, "Rooftop");
    command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::saved_location && command.choice == 1);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.location == LocationAction::move_here && command.choice == 1);
    go(menu, "Rename");
    CHECK(menu.typing() && menu.query() == "Rooftop");
    CHECK(menu.handle(Action::select).location == LocationAction::rename);
    menu.set_locations(list, ToolResult::location_renamed, 0);
    CHECK(menu.page().kind == PageKind::locations && menu.selected().label == "Bank");
    go(menu, "Bank");
    while (menu.selected().label != "Delete")
        menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::confirm_delete);
    CHECK(menu.handle(Action::select).location == LocationAction::remove);
}

void test_camera()
{
    Menu menu;
    menu.open_camera(ToolResult::camera_refused);
    CHECK(menu.page().kind == PageKind::camera && menu.result == ToolResult::camera_refused && menu.rows() == 5);
    CHECK(menu.selected().label == "Start free camera" && menu.handle(Action::select).tool == Tool::free_camera);
    menu.filming = true;
    CHECK(menu.selected().label == "Stop free camera");
    menu.handle(Action::down);
    menu.handle(Action::left);
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "Slow" && menu.preferences.camera.speed == CameraSpeed::slow);
    menu.handle(Action::down);
    for (int i = 0; i < 20; ++i)
        menu.handle(Action::right);
    CHECK(menu.preferences.camera.fov == 110);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.freeze_world && menu.selected().on);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::to_camera);
    menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::home && menu.selected().label == "Camera");
}

void test_driving()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Performance");
    CHECK(menu.page().kind == PageKind::performance && menu.rows() == 6);
    menu.handle(Action::right);
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "2x");
    menu.handle(Action::down);
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "Normal");
    menu.handle(Action::right);
    CHECK(menu.selected().shown_value() == "+25%");
    menu.handle(Action::down);
    menu.handle(Action::select);
    CHECK(menu.enabled(Toggle::drift_mode));
    menu.handle(Action::back);
    go(menu, "Drive to waypoint");
    CHECK(menu.page().kind == PageKind::autopilot && menu.selected().label == "Start driving");
    CHECK(menu.handle(Action::select).tool == Tool::drive);
    menu.driving = true;
    CHECK(menu.selected().label == "Stop driving");
    menu.handle(Action::down);
    menu.handle(Action::right);
    menu.handle(Action::down);
    menu.handle(Action::right);
    CHECK((menu.preferences.drive == DriveOptions{DriveStyle::fast, 100}) && menu.selected().shown_value() == "100 km/h");
    menu.preferences.loadouts[0] = {0x5875B5DC};
    menu.home();
    go(menu, "Settings");
    go(menu, 5);
    CHECK(menu.preferences.tuning.power == 200 && menu.preferences.drive.speed == 100);
    CHECK(menu.preferences.loadouts[0].count == 1);
}

void test_customize()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Customize");
    CHECK(menu.page().kind == PageKind::customize && menu.rows() == 6);
    while (menu.selected().label != "Dirt")
        menu.handle(Action::down);
    CHECK(menu.selected().shown_value() == "-" && menu.handle(Action::right).tool == Tool::set_dirt);
    menu.dirt = 9;
    auto command = menu.handle(Action::right);
    CHECK(command.tool == Tool::set_dirt && command.choice == 10 && menu.selected().shown_value() == "Filthy");
    CHECK(menu.handle(Action::right).choice == 10);
    CHECK(menu.handle(Action::select).choice == 0 && menu.selected().shown_value() == "Clean");
    go(menu, "Plate");
    CHECK(menu.page().kind == PageKind::plate && menu.rows() == 3);
    menu.handle(Action::back);
    go(menu, "Lights & sirens");
    CHECK(menu.page().kind == PageKind::lights && menu.rows() == 7);
    menu.lights = bit(Light::hazards);
    menu.handle(Action::down);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::switch_light && command.choice == static_cast<int>(Light::hazards));
    CHECK(menu.selected().on && !menu.preferences.toggles);
}

void test_plates()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Customize");
    go(menu, "Plate");
    go(menu, 1);
    CHECK(menu.result == ToolResult::type_plate_first && !menu.selected().on);
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::plate_text && menu.typing());
    for (const char letter : std::string_view("vice-city'86"))
        menu.type(letter);
    CHECK(menu.selected().label == "VICECITY" && menu.selected().shown_value() == "8 of 8");
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::set_plate);
    CHECK(menu.page().kind == PageKind::plate && menu.preferences.plate.view() == "VICECITY");
    CHECK(menu.selected().detail == "VICECITY");
    go(menu, 1);
    CHECK(menu.selected().on && menu.preferences.has(SpawnOption::custom_plate));
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::random_plate);

    const auto plate = menu.page();
    menu.home();
    go(menu, "Settings");
    go(menu, 5);
    CHECK(menu.preferences.plate.view() == "VICECITY" && !menu.preferences.has(SpawnOption::custom_plate));
    menu.home();
    go(menu, "Vehicle");
    go(menu, "Customize");
    go(menu, "Plate");
    CHECK(menu.page() == plate);

    menu.prompts = Prompts::playstation;
    CHECK(menu.handle(Action::select).tool == Tool::set_plate && menu.page() == plate);
    menu.prompts = Prompts::keyboard;
    go(menu, 1);
    go(menu, 0);
    CHECK(menu.plate_input.query() == "VICECITY");
    for (int i = 0; i < 8; ++i)
        menu.type(erase_only);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::plate_removed);
    CHECK(menu.preferences.plate.empty() && !menu.preferences.has(SpawnOption::custom_plate));
    menu.prompts = Prompts::xbox;
    go(menu, 0);
    CHECK(menu.page() == plate && menu.result == ToolResult::typing_needs_keyboard);
    menu.prompts = Prompts::keyboard;
    menu.plate_problem = ToolResult::needs_known_build;
    go(menu, 0);
    CHECK(menu.page() == plate && menu.result == ToolResult::needs_known_build);
    menu.preferences.plate = clean_plate("VICE6");
    go(menu, 1);
    CHECK(menu.result == ToolResult::needs_known_build && !menu.selected().on);
}

void test_animations()
{
    Menu menu;
    go(menu, 1);
    go(menu, 7);
    CHECK(menu.page().kind == PageKind::animations && menu.rows() == 11);
    CHECK(menu.handle(Action::select).tool == Tool::stop_animation);
    go(menu, 3);
    CHECK(menu.rows() == 164 && pages::view(menu, menu.page()).title == "Sit");
    menu.handle(Action::up);
    CHECK(menu.row() == 163);
    menu.handle(Action::left);
    CHECK(menu.row() == 159);
    const auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::play_animation && command.animation == menu.selected().animation && command.animation);
    menu.handle(Action::back);
    menu.search.text[0] = 'z';
    menu.search.length = 1;
    go(menu, 1);
    CHECK(menu.typing() && menu.rows() == 1 && menu.query().empty());
    for (const char letter : std::string_view("twerk"))
        menu.type(letter);
    CHECK(menu.query() == "twerk" && menu.rows() == 5 && menu.row() == 1 && menu.selected().detail == "Dance");
    CHECK(menu.search.query() == "z" && menu.handle(Action::select).tool == Tool::play_animation);
    menu.handle(Action::back);
    menu.prompts = Prompts::xbox;
    go(menu, 1);
    CHECK(menu.page().kind == PageKind::animations && menu.result == ToolResult::needs_keyboard);
}

void search_for(Menu& menu, std::string_view text)
{
    menu.home();
    menu.menu_search = {};
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::menu_search && menu.typing());
    for (const char letter : text)
        menu.type(letter);
}

bool finds(const Menu& menu, std::string_view label)
{
    for (int i = 1; i < menu.rows(); ++i) {
        if (pages::row(menu, menu.page(), i).label == label)
            return true;
    }
    return false;
}

void test_menu_search()
{
    Menu menu;
    menu.prompts = Prompts::xbox;
    go(menu, 0);
    CHECK(menu.page().kind == PageKind::home && menu.result == ToolResult::needs_keyboard);
    menu.prompts = Prompts::keyboard;

    search_for(menu, "nit");
    CHECK(menu.rows() >= 2 && menu.row() == 1 && menu.selected().toggle == Toggle::nitrous);
    CHECK(menu.selected().detail == "Performance" && menu.source().kind == PageKind::performance);
    menu.handle(Action::select);
    CHECK(menu.enabled(Toggle::nitrous) && menu.selected().on && menu.page().kind == PageKind::menu_search);

    search_for(menu, "tires");
    CHECK(finds(menu, "Bulletproof tires") && finds(menu, "Repair vehicle"));
    search_for(menu, "ENGINE pow");
    CHECK(menu.rows() == 2 && menu.selected().setting == Setting::engine_power);
    CHECK(menu.selected().note == "In Vehicle \xE2\x80\xBA Performance");
    menu.handle(Action::right);
    CHECK(menu.preferences.tuning.power == 150 && menu.selected().shown_value() == "1.5x");

    search_for(menu, "car");
    CHECK(menu.selected().tool == Tool::bring_car);
    search_for(menu, "sniper");
    CHECK(finds(menu, "Snipers"));
    search_for(menu, "banshee");
    CHECK(menu.selected().kind == RowKind::car && !menu.selected().detail.empty());
    CHECK(menu.handle(Action::select).kind == Command::Kind::spawn);
    search_for(menu, "twerk");
    CHECK(menu.handle(Action::select).tool == Tool::play_animation);
    search_for(menu, "repair");
    CHECK(menu.handle(Action::select).tool == Tool::repair);

    search_for(menu, "vehicle");
    CHECK(menu.selected().target.kind == PageKind::vehicle);
    const int results = menu.rows();
    menu.handle(Action::select);
    CHECK(menu.page().kind == PageKind::vehicle && menu.navigator.levels_open() == 3);
    go(menu, "Spawn vehicle");
    go(menu, 3);
    go(menu, 1);
    CHECK(menu.page().kind == PageKind::class_cars && menu.navigator.levels_open() == 6);
    for (int i = 0; i < 4; ++i)
        menu.handle(Action::back);
    CHECK(menu.page().kind == PageKind::menu_search && menu.rows() == results);

    search_for(menu, "save what");
    menu.loadout = 4;
    CHECK(menu.selected().kind == RowKind::link && menu.selected().target.kind == PageKind::loadouts);
    menu.loadout = 0;
    CHECK(menu.selected().tool == Tool::save_loadout);
    search_for(menu, "a");
    CHECK(menu.rows() == 51);
    search_for(menu, "  ");
    CHECK(menu.rows() == 1);
    search_for(menu, "zzzz");
    CHECK(menu.rows() == 1 && menu.source().kind == PageKind::menu_search);
}

void test_profiles()
{
    Menu menu;
    menu.preferences.toggles = bit(Toggle::god_mode) | bit(Toggle::freeze_time);
    menu.preferences.world.speed = 50;
    menu.preferences.drive.speed = 120;
    menu.preferences.loadouts[0] = {0x5875B5DC};
    const auto wild = setup_of(menu.preferences);
    while (menu.selected().label != "Profiles")
        menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::profile && command.profile == ProfileAction::refresh);
    CHECK(menu.page().kind == PageKind::profiles && menu.rows() == 4);

    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::everything_off && menu.preferences.toggles == 0 && menu.preferences.world.speed == 100);
    CHECK(menu.preferences.drive.speed == 120 && menu.preferences.loadouts[0].count == 1);

    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.page().kind == PageKind::profile_name);
    for (const char letter : std::string_view("Chaos"))
        menu.type(letter);
    CHECK(menu.selected().label == "Chaos" && menu.search.query().empty());
    command = menu.handle(Action::select);
    CHECK(command.profile == ProfileAction::save_new && menu.profile_name.query() == "Chaos");

    ProfileList list;
    list.count = 2;
    list.profiles[0].rename("Calm");
    list.profiles[1].rename("Chaos");
    list.profiles[1].setup = wild;
    menu.set_profiles(list, ToolResult::profile_failed, -1);
    CHECK(menu.page().kind == PageKind::profile_name);
    menu.set_profiles(list, ToolResult::profile_saved, 1);
    CHECK(menu.page().kind == PageKind::profiles && menu.row() == 5 && menu.selected().label == "Chaos");
    CHECK(menu.selected().shown_value().empty());
    menu.handle(Action::select);
    CHECK(menu.page() == (PageId{PageKind::profile, 1}) && pages::view(menu, menu.page()).title == "Chaos");
    menu.handle(Action::select);
    CHECK(menu.result == ToolResult::profile_loaded && setup_of(menu.preferences) == wild);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.profile == ProfileAction::overwrite && command.choice == 1);
    menu.handle(Action::up);
    menu.handle(Action::up);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::confirm_delete);
    menu.handle(Action::up);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    command = menu.handle(Action::select);
    CHECK(command.profile == ProfileAction::remove && command.choice == 1);
    list.count = 1;
    menu.set_profiles(list, ToolResult::profile_deleted, -1);
    CHECK(menu.page().kind == PageKind::profiles && menu.rows() == 5 && menu.row() == 4);

    menu.handle(Action::back);
    menu.handle(Action::select);
    menu.prompts = Prompts::xbox;
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.profile == ProfileAction::save_new && menu.profile_name.query().empty());
    CHECK(menu.page().kind == PageKind::profiles);
}

void test_places()
{
    Menu menu;
    menu.set_here({-820, 960});
    go(menu, "Teleport");
    go(menu, "Places");
    CHECK(menu.rows() == 12 && pages::row(menu, menu.page(), 11).label == "Shops");
    go(menu, "Shops");
    CHECK(menu.page().kind == PageKind::place_list && menu.rows() == 164);
    CHECK(menu.selected().label == "XYZ Market" && menu.selected().shown_value() == "40 m");
    auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::place && places::place(static_cast<std::uint16_t>(command.choice))->name == "XYZ Market");
    menu.handle(Action::right);
    CHECK(menu.row() == 4);
    menu.preferences.speedometer.unit = SpeedUnit::mph;
    menu.handle(Action::left);
    CHECK(menu.selected().shown_value() == "150 ft");
    menu.handle(Action::back);
    go(menu, "Food & drinks");
    const int last_row = menu.rows() - 1;
    CHECK(last_row > 300);
    menu.handle(Action::up);
    CHECK(menu.row() == last_row && menu.navigator.first() == last_row - 3);
    menu.handle(Action::down);
    CHECK(menu.row() == 0 && menu.navigator.first() == 0);
    menu.handle(Action::back);
    go(menu, "Search");
    for (const char letter : std::string_view("cafe orquidea"))
        menu.type(letter);
    CHECK(menu.rows() == 2 && menu.selected().label == "Cafe Orqu\xC3\xAD" "dea");
    for (int i = 0; i < 13; ++i)
        menu.type(erase_only);
    for (const char letter : std::string_view("247 gas"))
        menu.type(letter);
    CHECK(menu.rows() > 3 && menu.selected().label.starts_with("247 Gas"));

    Menu lost;
    go(lost, "Teleport");
    go(lost, "Places");
    go(lost, "Banks");
    CHECK(lost.selected().shown_value().empty() && !lost.place_list.sorted);
    lost.set_here({0, 0});
    CHECK(lost.place_list.sorted && !lost.selected().shown_value().empty());

    search_for(menu, "xyz market");
    CHECK(menu.selected().tool == Tool::place && menu.selected().shown_value() == "150 ft");
    CHECK(menu.source().kind == PageKind::place_list);
    CHECK(places::place(static_cast<std::uint16_t>(menu.handle(Action::select).choice))->name == "XYZ Market");
}

void test_police()
{
    Menu menu;
    go(menu, "Player");
    go(menu, "Wanted & police");
    CHECK(menu.rows() == 8);
    go(menu, "Crimes give no stars");
    CHECK(menu.enabled(Toggle::no_crimes));
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::clean_record);
    menu.handle(Action::down);
    CHECK(menu.selected().shown_value() == "-" && menu.handle(Action::select).kind == Command::Kind::none);
    CHECK(menu.result == ToolResult::story_character_only);
    menu.current_temper = Temper::psycho;
    CHECK(menu.selected().shown_value() == "Psycho");
    menu.handle(Action::right);
    const auto command = menu.handle(Action::select);
    CHECK(command.tool == Tool::set_temper && command.choice == 0 && menu.selected().shown_value() == "Professional");
}

void test_tools()
{
    Menu menu;
    go(menu, "Vehicle");
    go(menu, "Speedometer");
    menu.handle(Action::select);
    CHECK(menu.preferences.speedometer.shown && menu.selected().on);
    menu.handle(Action::down);
    menu.handle(Action::right);
    CHECK(menu.preferences.speedometer.unit == SpeedUnit::mph && menu.selected().shown_value() == "mph");
    menu.handle(Action::back);
    menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::bring_car);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::repair);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::wash);
    menu.handle(Action::back);
    go(menu, "World");
    menu.handle(Action::left);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::set_time && command.choice == 11);
    while (menu.selected().label != "Reveal map")
        menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none && menu.result == ToolResult::confirm_reveal);
    menu.handle(Action::up);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).kind == Command::Kind::none);
    CHECK(menu.handle(Action::select).tool == Tool::reveal_map);
    menu.handle(Action::back);
    go(menu, "Teleport");
    while (menu.selected().tool != Tool::location)
        menu.handle(Action::down);
    menu.handle(Action::left);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::location && command.choice == 17);
    menu.handle(Action::down);
    CHECK(menu.handle(Action::select).tool == Tool::to_my_car);
    menu.home();
    go(menu, "Controls");
    CHECK(menu.rows() == 7 && menu.selected().kind == RowKind::binding);
}

}

int main()
{
    test_tree();
    test_favorites();
    test_search();
    test_options_and_settings();
    test_weapons_and_world();
    test_arsenal();
    test_camera();
    test_driving();
    test_paint();
    test_parts();
    test_stance();
    test_garage();
    test_outfits();
    test_noclip();
    test_bodyguards();
    test_locations();
    test_customize();
    test_plates();
    test_animations();
    test_menu_search();
    test_profiles();
    test_tools();
    test_places();
    test_police();
    test_update();
    std::puts("navigation tests passed");
}
