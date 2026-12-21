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

void test_tree()
{
    Menu menu;
    CHECK(menu.page().kind == PageKind::home && menu.rows() == 7);
    CHECK(menu.handle(Action::back).kind == Command::Kind::close);
    menu.handle(Action::up);
    CHECK(menu.row() == 6 && menu.handle(Action::select).kind == Command::Kind::close);
    menu.home();
    go(menu, 1);
    CHECK(menu.page().kind == PageKind::vehicle && menu.selected().label == "Spawn vehicle");
    go(menu, 0);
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
    CHECK(menu.page().kind == PageKind::home && menu.row() == 1);
}

void test_favorites()
{
    Menu menu;
    go(menu, 1);
    go(menu, 0);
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
    go(menu, 1);
    go(menu, 0);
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
    go(menu, 1);
    go(menu, 0);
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
    go(menu, 4);
    go(menu, 3);
    CHECK(menu.preferences.spawn_options == default_spawn_options && menu.preferences.scale == 100);
    CHECK(menu.preferences.favorites.count == 1 && menu.preferences.recent.count == 1);
    CHECK(menu.preferences.toggles == bit(Toggle::god_mode));
    menu.home();
    go(menu, 4);
    menu.handle(Action::select);
    CHECK(menu.preferences.scale == 105);
    menu.preferences.scale = 125;
    menu.handle(Action::right);
    CHECK(menu.preferences.scale == 125);
    menu.handle(Action::select);
    CHECK(menu.preferences.scale == 80);
}

void test_tools()
{
    Menu menu;
    go(menu, 1);
    menu.handle(Action::down);
    auto command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::repair);
    menu.handle(Action::down);
    command = menu.handle(Action::select);
    CHECK(command.kind == Command::Kind::tool && command.tool == Tool::wash);
    menu.handle(Action::back);
    go(menu, 3);
    menu.handle(Action::left);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::set_time && command.choice == 11);
    menu.handle(Action::back);
    go(menu, 2);
    menu.handle(Action::down);
    menu.handle(Action::left);
    command = menu.handle(Action::select);
    CHECK(command.tool == Tool::location && command.choice == 17);
    menu.home();
    go(menu, 5);
    CHECK(menu.rows() == 7 && menu.selected().kind == RowKind::binding);
}

}

int main()
{
    test_tree();
    test_favorites();
    test_search();
    test_options_and_settings();
    test_tools();
    std::puts("navigation tests passed");
}
