#include "gameplay/vehicle/catalog/vehicles.hpp"
#include "input/gamepad.hpp"
#include "platform/platform.hpp"
#include "vise/controls.hpp"
#include "../gameplay/crowd.hpp"
#include "../gameplay/world.hpp"

#include <vise_game.hpp>
#include <vise_natives.hpp>
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <utility>

VISE_PLUGIN_ENTRY(const vise_host_api_v1*, vise_plugin_info_v1*);
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*);

namespace {

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

bool foreground = true;
thread_local bool on_menu_thread = false;
std::uint64_t clock_ms = 1000;
bool menu_open = false;
bool in_tick = false;
std::string_view missing;
std::string_view build = "1.0.2.1";
vise_tick_fn tick{};
vise_key_fn key{};
vise_hud_fn hud{};
int rectangles = 0;
int labels = 0;
veyron::Gamepad pad;
int polls = 0;
bool reading_controller = false;
std::string screen;
std::string chosen;
bool dash_expected = false;
bool bar_expected = false;
bool flying = false;
bool swapping = false;
std::set<int> held_keys;
std::filesystem::path preferences;
test::World world;
test::Crowd crowd;
std::set<std::uint32_t> disabled[3];
bool fail_controls = false;
bool bridge_available = true;
bool pad_blocked = false;
std::set<int> blocked_keys;
std::set<int> extra_keys;
unsigned opener = VK_F3;
std::uint32_t expected_flags = VH_BLOCK_PAD_NAV;
bool watching_pad = false;
std::string clipboard;
std::filesystem::path shown;

vise_host_api_v1 make_host()
{
    vise_host_api_v1 host{};
    host.size = sizeof(host);
    host.abi_major = VISE_ABI_MAJOR;
    host.abi_minor = VISE_ABI_MINOR;
    host.query_capability = [](void*, vise_str_view_t name, int32_t* present) {
        *present = vise::view(name) != missing;
        return VISE_OK;
    };
    host.target_image = [](void*, vise_target_image_info_v1* target) {
        target->build = vise::view(build);
        return VISE_OK;
    };
    host.resolve_native_name = [](void*, vise_str_view_t name, uint64_t* out) {
        return crowd.resolve(vise::view(name), *out) ? VISE_OK : world.resolve(vise::view(name), *out);
    };
    host.is_menu_open = [](void*, int32_t* open) {
        *open = menu_open;
        return VISE_OK;
    };
    host.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) {
        CHECK(in_tick);
        if (hash == vise::natives::PAD::DISABLE_CONTROL_ACTION) {
            CHECK(call->arg_count == 3 && call->args[2] == 1);
            const auto group = call->args[0];
            CHECK(group == 0 || group == 2);
            CHECK(disabled[group].insert(static_cast<std::uint32_t>(call->args[1])).second || swapping);
            return fail_controls ? VISE_ERR_UNAVAILABLE : VISE_OK;
        }
        if (const auto handled = crowd.invoke(world, hash, *call))
            return *handled;
        return world.invoke(hash, *call);
    };
    host.register_tick = [](void*, vise_tick_fn fn, void*, vise_handle_t* handle) {
        tick = fn;
        *handle = {1, 1};
        return VISE_OK;
    };
    host.register_hud = [](void*, vise_hud_fn fn, void*, vise_handle_t* handle) {
        hud = fn;
        *handle = {2, 1};
        return VISE_OK;
    };
    host.register_key = [](void*, vise_key_fn fn, void*, vise_handle_t* handle) {
        key = fn;
        *handle = {3, 1};
        return VISE_OK;
    };
    host.unregister_tick = [](void*, vise_handle_t handle) {
        CHECK(tick && handle.id == 1);
        tick = nullptr;
        return VISE_OK;
    };
    host.unregister_hud = [](void*, vise_handle_t handle) {
        CHECK(hud && handle.id == 2);
        hud = nullptr;
        return VISE_OK;
    };
    host.unregister_key = [](void*, vise_handle_t handle) {
        CHECK(key && handle.id == 3);
        key = nullptr;
        return VISE_OK;
    };
    return host;
}

std::string read_settings()
{
    std::ifstream file(preferences);
    return {std::istreambuf_iterator<char>(file), {}};
}

void render(bool visible)
{
    vise_draw_api_v1 draw{};
    draw.size = offsetof(vise_draw_api_v1, draw_game_backdrop);
    draw.viewport_width = 1920;
    draw.viewport_height = 1080;
    draw.draw_line = [](void*, float, float, float, float, float, float, float, float, float) {};
    draw.draw_rect = [](void*, float x, float y, float w, float h, float, float, float, float, float) {
        CHECK(bar_expected    ? x >= 0 && y > 950 && x + w < 1921 && y + h < 1081
              : dash_expected ? x > 1600 && y > 900 && x + w < 1900 && y + h < 1060
                              : x >= 0 && y > 115 && x + w < 550 && y + h < 700);
        ++rectangles;
    };
    draw.draw_text_px = [](void*, float, float, vise_str_view_t text, float, int32_t,
                           float red, float, float, float, int32_t) {
        if (red < 0.2f && chosen.empty())
            chosen = vise::view(text);
        CHECK(!vise::view(text).empty());
        screen.append(vise::view(text));
        screen += '\n';
        ++labels;
    };
    rectangles = labels = 0;
    screen.clear();
    chosen.clear();
    hud(nullptr, &draw);
    CHECK(visible || dash_expected || bar_expected ? rectangles > 0 && labels > 0 : rectangles == 0 && labels == 0);
}

bool filming()
{
    return world.filming || !world.passable.empty();
}

void step(bool visible)
{
    const auto previous_polls = polls;
    pad_blocked = false;
    blocked_keys.clear();
    for (auto& actions : disabled)
        actions.clear();
    in_tick = true;
    tick(nullptr, 1.0 / 60.0);
    in_tick = false;
    const bool navigated = polls != previous_polls && !watching_pad;
    const bool captured = bridge_available && navigated;
    CHECK(pad_blocked == captured);
    if (captured) {
        std::set<int> menu_keys{static_cast<int>(opener), VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_BACK};
        if (flying)
            menu_keys.insert({'W', 'A', 'S', 'D', 'Q', 'E', 'Z', 'X', VK_SPACE, VK_SHIFT, VK_CONTROL});
        menu_keys.insert(extra_keys.begin(), extra_keys.end());
        CHECK(blocked_keys == menu_keys);
    } else {
        CHECK(blocked_keys.empty());
    }
    if (!navigated) {
        CHECK(!visible && disabled[0].empty() && disabled[2].empty());
    } else if (fail_controls) {
        CHECK(disabled[0].size() == 1 && disabled[2].empty());
    } else {
        CHECK(disabled[0] == disabled[2]);
        for (auto name : {"INPUT_PHONE", "INPUT_HUD_SPECIAL", "INPUT_VEH_RADIO_WHEEL",
                          "INPUT_DETONATE", "INPUT_JUMP", "INPUT_DUCK", "INPUT_VEH_HANDBRAKE",
                          "INPUT_GAME_MENU_UP", "INPUT_GAME_MENU_DOWN", "INPUT_GAME_MENU_LEFT",
                          "INPUT_GAME_MENU_RIGHT", "INPUT_GAME_MENU_ACCEPT", "INPUT_GAME_MENU_CANCEL"})
            CHECK(disabled[0].contains(vise::game::joaat32(name)));
        for (auto name : {"INPUT_MOVE_LR", "INPUT_MOVE_UD", "INPUT_LOOK_LR", "INPUT_LOOK_UD",
                          "INPUT_SPRINT", "INPUT_ATTACK", "INPUT_AIM", "INPUT_VEH_MOVE_LR",
                          "INPUT_VEH_ACCELERATE", "INPUT_VEH_BRAKE", "INPUT_VEH_EXIT", "INPUT_COVER"})
            CHECK(disabled[0].contains(vise::game::joaat32(name)) ==
                  (filming() && std::string_view(name) != "INPUT_LOOK_LR" && std::string_view(name) != "INPUT_LOOK_UD"));
    }
    render(visible);
}

void swap_input()
{
    swapping = in_tick = true;
    pad_blocked = false;
    blocked_keys.clear();
    for (auto& actions : disabled)
        actions.clear();
    tick(nullptr, 1.0 / 60.0);
    swapping = in_tick = false;
}

void toggle()
{
    key(nullptr, opener, 1, 0);
    key(nullptr, opener, 0, 0);
}

void press(unsigned vk)
{
    key(nullptr, vk, 1, 0);
    key(nullptr, vk, 0, 0);
    step(true);
}

void pick(std::string_view label)
{
    for (int i = 0; i < 60 && chosen != label; ++i)
        press(VK_DOWN);
    CHECK(chosen == label);
}

void open(std::string_view label)
{
    pick(label);
    press(VK_RETURN);
}

void test_tools()
{
    step(false);
    world.calls = 0;
    toggle();
    step(true);
    CHECK(screen.find("Player") != std::string::npos && world.calls == 0);
    open("Vehicle");
    CHECK(screen.find("Customize") != std::string::npos && world.calls == 0);
    open("Repair vehicle");
    CHECK(screen.find("Enter a vehicle") != std::string::npos && !world.repairs);
    world.in_vehicle = true;
    world.exists = false;
    press(VK_RETURN);
    CHECK(!world.repairs);
    world.exists = true;
    press(VK_RETURN);
    CHECK(screen.find("Vehicle repaired") != std::string::npos);
    key(nullptr, VK_RETURN, 1, VISE_KEY_MOD_REPEAT);
    step(true);
    CHECK(world.repairs == 1 && world.tyres == 255 && world.health == 3);
    press(VK_BACK);
    CHECK(screen.find("4  /  11") != std::string::npos);
    open("Player");
    CHECK(screen.find("Vehicle repaired") == std::string::npos);
    open("Wanted & police");
    CHECK(screen.find("PLAYER") != std::string::npos && screen.find("Clear wanted & heat") != std::string::npos);
    world.mission = true;
    press(VK_RETURN);
    CHECK(screen.find("Free roam only") != std::string::npos && !world.clears);
    world.mission = false;
    world.alive = false;
    press(VK_RETURN);
    CHECK(screen.find("Player unavailable") != std::string::npos && !world.clears);
    world.alive = true;
    world.failure = vise::natives::PLAYER::CLEAR_PLAYER_WANTED_LEVEL;
    press(VK_RETURN);
    CHECK(screen.find("Unavailable") != std::string::npos && !world.clears);
    world.failure = 0;
    press(VK_RETURN);
    CHECK(screen.find("Checking heat") != std::string::npos && world.wanted == 0);
    clock_ms += 500;
    step(true);
    CHECK(screen.find("Heat clear unavailable") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("Checking heat") != std::string::npos && world.clears == 1);
    press(VK_BACK);
    clock_ms += 500;
    step(true);
    CHECK(world.clears == 1 && screen.find("Heat clear") == std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Balance") != std::string::npos && screen.find("$250") != std::string::npos);
    for (int i = 0; i < 3; ++i)
        press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Wallet: $1,250") != std::string::npos && world.wallet == 1250);
    press(VK_BACK);
    press(VK_BACK);
    open("World");
    CHECK(screen.find("12:00") != std::string::npos);
    for (int i = 0; i < 12; ++i)
        press(VK_RIGHT);
    CHECK(screen.find("00:00") != std::string::npos && !world.changes);
    pad = {5, veyron::Prompts::playstation};
    step(true);
    pad.x = -32767;
    step(true);
    CHECK(screen.find("23:00") != std::string::npos && !world.changes);
    pad.x = 0;
    pad.select = true;
    step(true);
    step(true);
    CHECK(screen.find("Time set") != std::string::npos && world.changes == 1 && world.hour == 23);
    pad = {};
    step(true);
    press(VK_RIGHT);
    CHECK(screen.find("Time set") == std::string::npos && world.changes == 1);
    world.apply = false;
    press(VK_RETURN);
    CHECK(screen.find("Could not confirm") != std::string::npos);
    world.apply = true;
    press(VK_BACK);
    CHECK(screen.find("6  /  11") != std::string::npos);
    open("Player");
    pick("God mode");
    CHECK(screen.find("God mode") != std::string::npos && screen.find("TURN ON") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("TURN OFF") != std::string::npos);
    CHECK(world.invincible.contains(world.player.lo) && !world.stances);
    toggle();
    step(false);
    CHECK(read_settings().find("remember_toggles=1\ntoggles=god_mode\nrun_speed=100\n") != std::string::npos);
    world.invincible.clear();
    clock_ms += 300;
    step(false);
    CHECK(world.invincible.contains(world.player.lo));
    toggle();
    step(true);
    press(VK_RETURN);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("TURN ON") != std::string::npos && world.invincible.empty() && world.stances == 1);
    toggle();
    step(false);
    CHECK(read_settings().find("toggles=\n") != std::string::npos);
}

void wait_for(std::string_view text)
{
    for (int i = 0; i < 40 && screen.find(text) == std::string::npos; ++i) {
        clock_ms += 16;
        step(true);
    }
    CHECK(screen.find(text) != std::string::npos);
}

void test_spawning()
{
    world = {};
    toggle();
    step(true);
    open("Vehicle");
    open("Spawn vehicle");
    CHECK(screen.find("Browse by class") != std::string::npos && screen.find("Spawn options") == std::string::npos);
    press(VK_DOWN);
    press(VK_DOWN);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Super") != std::string::npos && screen.find("BROWSE BY CLASS") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("Progen Emerus") != std::string::npos);
    CHECK(screen.find("VEHICLE") != std::string::npos && screen.find("PIN") != std::string::npos);
    extra_keys = {'F'};
    press('F');
    CHECK(screen.find("Pinned to favorites") != std::string::npos);
    press(VK_RETURN);
    CHECK(world.requested == veyron::catalog::vehicle(0)->hash);
    wait_for("Spawned Progen Emerus");
    CHECK(world.seat == world.spawned && world.tracker == 0 && world.engines.contains(91));
    press(VK_BACK);
    extra_keys.clear();
    press(VK_BACK);
    press(VK_UP);
    press(VK_UP);
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("Type a car name") != std::string::npos);
    expected_flags = VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD;
    for (int vk = '0'; vk <= 'Z'; ++vk) {
        if (vk <= '9' || vk >= 'A')
            extra_keys.insert(vk);
    }
    extra_keys.insert({VK_SPACE, VK_OEM_7, VK_OEM_MINUS});
    for (const char letter : std::string_view("BANSHEE"))
        key(nullptr, letter, 1, 0);
    step(true);
    CHECK(screen.find("banshee") != std::string::npos && screen.find("Bravado Banshee") != std::string::npos);
    CHECK(screen.find("ERASE") != std::string::npos);
    world.spawned = {92, 0x9200};
    world.created = false;
    world.tracker = 0x2147F71C;
    press(VK_RETURN);
    wait_for("Spawned Bravado Banshee");
    CHECK(world.seat.lo == 92 && world.deleted.contains(91));
    toggle();
    step(false);
    expected_flags = VH_BLOCK_PAD_NAV;
    extra_keys.clear();
    const auto saved = read_settings();
    CHECK(saved.find("spawn_options=warp_in,delete_previous,ready,remove_tracker\n") != std::string::npos);
    CHECK(saved.find("favorites=emerus\nrecent=banshee,emerus\n") != std::string::npos);
}

void test_arsenal()
{
    world = {};
    world.carried = {0x5DD5E66D, 0x5875B5DC};
    toggle();
    step(true);
    press(VK_DOWN);
    press(VK_RETURN);
    press(VK_RETURN);
    CHECK(screen.find("Mine 1") != std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("This loadout is empty") != std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Loadout saved") != std::string::npos);
    world.carried.clear();
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("Getting weapons") != std::string::npos);
    wait_for("Loadout ready");
    CHECK(world.carried.size() == 2 && world.armor[0] == 80);
    press(VK_BACK);
    press(VK_DOWN);
    press(VK_RETURN);
    press(VK_RETURN);
    CHECK(screen.find("Duke 1922") != std::string::npos);
    press(VK_RETURN);
    wait_for("Got Duke 1922");
    CHECK(world.in_hand == 0x63701876);
    toggle();
    step(false);
    CHECK(read_settings().find("drive_speed=80\nloadout1=5875B5DC,5DD5E66D\nloadout2=\nloadout3=\n") != std::string::npos);
}

void test_driving()
{
    using Task = test::World::Task;
    world = {};
    world.in_vehicle = true;
    world.waypoint = true;
    world.waypoint_at = {10, 2000, 0};
    world.speed = 10;
    toggle();
    step(true);
    open("Vehicle");
    open("Drive to waypoint");
    press(VK_RETURN);
    CHECK(screen.find("On the way") != std::string::npos && screen.find("Stop driving") != std::string::npos);
    CHECK(world.task == Task::route);
    press(VK_RETURN);
    CHECK(screen.find("Stopped driving") != std::string::npos && world.task == Task::none);
    press(VK_RETURN);
    toggle();
    watching_pad = true;
    step(false);
    clock_ms += 1500;
    step(false);
    CHECK(world.task == Task::route && reading_controller);
    pad = {1, veyron::Prompts::xbox};
    pad.steering = true;
    step(false);
    CHECK(world.task == Task::none);
    step(false);
    CHECK(!reading_controller);
    watching_pad = false;
    pad = {};
    toggle();
    step(true);
    open("Vehicle");
    open("Drive to waypoint");
    press(VK_RETURN);
    CHECK(world.task == Task::route);
    clock_ms += 400;
    step(true);
    clock_ms += 400;
    step(true);
    clock_ms += 400;
    press('W');
    CHECK(screen.find("driving again") != std::string::npos && world.task == Task::none);
    toggle();
    step(false);
}

void test_animation()
{
    world = {};
    toggle();
    step(true);
    press(VK_RETURN);
    open("Animations");
    CHECK(screen.find("Stop animation") != std::string::npos);
    press(VK_DOWN);
    press(VK_DOWN);
    press(VK_RETURN);
    press(VK_RETURN);
    CHECK(world.scenario && screen.find("Playing") != std::string::npos);
    clock_ms += 400;
    press('W');
    CHECK(world.scenario);
    toggle();
    watching_pad = true;
    clock_ms += 800;
    step(false);
    CHECK(world.scenario && reading_controller);
    key(nullptr, 'W', 1, 0);
    step(false);
    CHECK(!world.scenario);
    step(false);
    CHECK(!reading_controller);
    watching_pad = false;
}

void type(std::string_view text)
{
    for (const char letter : text)
        key(nullptr, static_cast<unsigned char>(letter), 1, 0);
    step(true);
}

void expect_typing(bool on)
{
    expected_flags = on ? VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD : VH_BLOCK_PAD_NAV;
    extra_keys.clear();
    if (!on)
        return;
    for (int vk = '0'; vk <= 'Z'; ++vk) {
        if (vk <= '9' || vk >= 'A')
            extra_keys.insert(vk);
    }
    extra_keys.insert({VK_SPACE, VK_OEM_7, VK_OEM_MINUS});
}

void test_menu_search()
{
    world = {};
    toggle();
    step(true);
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("Search the whole menu") != std::string::npos);
    expect_typing(true);
    type("GOD");
    CHECK(screen.find("God mode") != std::string::npos && screen.find("Vehicle god mode") != std::string::npos);
    press(VK_RETURN);
    CHECK(world.invincible.contains(world.player.lo) && screen.find("TURN OFF") != std::string::npos);
    toggle();
    step(false);
    expect_typing(false);
}

void test_profiles()
{
    const auto folder = preferences.parent_path() / "Veyron" / "profiles";
    toggle();
    step(true);
    open("Profiles");
    CHECK(screen.find("Everything off") != std::string::npos && screen.find("1  /  4") != std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    expect_typing(true);
    type("CHAOS");
    press(VK_RETURN);
    expect_typing(false);
    CHECK(screen.find("Profile saved") != std::string::npos && screen.find("5  /  5") != std::string::npos);
    CHECK(std::filesystem::exists(folder / "chaos.json") && screen.find("Active") != std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Everything is back to normal") != std::string::npos);
    clock_ms += 300;
    step(true);
    CHECK(world.invincible.empty());
    press(VK_UP);
    CHECK(screen.find("Active") == std::string::npos);
    press(VK_RETURN);
    press(VK_RETURN);
    CHECK(screen.find("Profile loaded") != std::string::npos);
    clock_ms += 300;
    step(true);
    CHECK(world.invincible.contains(world.player.lo));
    press(VK_DOWN);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(shown == folder / "chaos.json");
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(clipboard.find("\"god_mode\"") != std::string::npos);
    press(VK_DOWN);
    press(VK_RETURN);
    CHECK(screen.find("Press again") != std::string::npos && std::filesystem::exists(folder / "chaos.json"));
    press(VK_RETURN);
    CHECK(screen.find("Profile deleted") != std::string::npos && std::filesystem::is_empty(folder));
    press(VK_RETURN);
    CHECK(shown == folder);
    clipboard = "look at this ```json\n" + clipboard + "```";
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("Profile added") != std::string::npos && std::filesystem::exists(folder / "chaos.json"));
    clipboard = "hello";
    press(VK_UP);
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("no profile on the clipboard") != std::string::npos);
    press(VK_UP);
    press(VK_UP);
    press(VK_RETURN);
    toggle();
    step(false);
    CHECK(read_settings().find("toggles=\n") != std::string::npos);
    std::filesystem::remove_all(folder.parent_path());
}

void test_last_car()
{
    world = {};
    world.cars = {92};
    world.model = veyron::catalog::vehicle(veyron::catalog::find_model("banshee"))->hash;
    world.in_vehicle = true;
    clock_ms += 1000;
    step(false);
    world.in_vehicle = false;
    toggle();
    step(true);
    open("Vehicle");
    open("Bring my car");
    wait_for("Here's your car");
    CHECK(world.moves == 1 && !world.creates);
    world.exists = false;
    press(VK_RETURN);
    CHECK(screen.find("Spawning") != std::string::npos);
    wait_for("Your car was gone");
    CHECK(world.creates && world.requested == world.model);
    toggle();
    step(false);
}

void test_speedometer()
{
    world = {};
    world.in_vehicle = true;
    world.speed = 50;
    toggle();
    step(true);
    open("Vehicle");
    open("Speedometer");
    press(VK_RETURN);
    CHECK(screen.find("TURN OFF") != std::string::npos && screen.find("KM/H") == std::string::npos);
    toggle();
    dash_expected = true;
    step(false);
    CHECK(screen == "KM/H\n1\n8\n0\n");
    CHECK(read_settings().find("speedometer=1\nspeed_unit=kmh\nspeedometer_position=bottom_right\n") != std::string::npos);
    for (int i = 0; i < 20; ++i) {
        clock_ms += 16;
        world.game_time += 16;
        step(false);
    }
    menu_open = true;
    dash_expected = false;
    step(false);
    menu_open = false;
    world.game_time += 16;
    dash_expected = true;
    step(false);
    clock_ms += 300;
    dash_expected = false;
    step(false);
    world.game_time += 16;
    world.in_vehicle = false;
    step(false);
    toggle();
    step(true);
    open("Vehicle");
    open("Speedometer");
    press(VK_RETURN);
    toggle();
    step(false);
}

void test_garage()
{
    const auto folder = preferences.parent_path() / "Veyron" / "garage";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "weekend.json") << R"({"veyron_car": 1, "name": "Weekend", "model": "banshee", "plate": "VICE6"})";
    std::ofstream(folder / "broken.json") << "{";
    world = {};
    world.in_vehicle = true;
    toggle();
    step(true);
    open("Vehicle");
    open("Customize");
    for (const auto* page : {"Paint", "Parts", "Stance"}) {
        pick(page);
        press(VK_RETURN);
        CHECK(screen.find("Needs GTA VI 1.0.2.1") != std::string::npos && screen.find("CUSTOMIZE") != std::string::npos);
    }
    press(VK_BACK);
    open("My garage");
    press(VK_RETURN);
    CHECK(screen.find("Needs GTA VI 1.0.2.1") != std::string::npos && screen.find("1  /  2") != std::string::npos);
    open("Weekend");
    press(VK_RETURN);
    CHECK(screen.find("Spawning") != std::string::npos);
    wait_for("Needs GTA VI 1.0.2.1");
    CHECK(world.created);
    toggle();
    step(false);
    std::filesystem::remove_all(folder.parent_path());
}

void test_outfits()
{
    using vise::game::joaat32;
    const auto folder = preferences.parent_path() / "Veyron" / "outfits";
    world = {};
    world.character = joaat32("player_jason");
    world.tags = {{0x10, joaat32("heads")}, {0x20, joaat32("tops")}, {0x21, joaat32("tops")}};
    world.worn = {{0x10, 1}, {0x20, 2}};
    toggle();
    step(true);
    open("Player");
    open("Outfits");
    press(VK_RETURN);
    CHECK(screen.find("Outfit saved") != std::string::npos && std::filesystem::exists(folder / "Jason outfit.json"));
    world.worn = {{0x10, 1}, {0x21, 2}};
    open("Jason outfit");
    press(VK_RETURN);
    CHECK(screen.find("Changing") != std::string::npos);
    const auto settle = [] {
        for (int i = 0; i < 3; ++i) {
            clock_ms += 400;
            step(true);
        }
    };
    settle();
    wait_for("It's on");
    CHECK(world.worn.contains(0x20) && !world.worn.contains(0x21) && world.collections.empty());
    press(VK_BACK);
    open("Undo outfit change");
    settle();
    wait_for("Your old clothes are back");
    CHECK(world.worn.contains(0x21));
    toggle();
    step(false);
    std::filesystem::remove_all(folder.parent_path());
}

void test_noclip()
{
    world = {};
    world.game_view = {0, 0, 0};
    world.ground = 0.f;
    toggle();
    step(true);
    open("Player");
    open("Movement");
    pick("Start noclip");
    flying = bar_expected = true;
    expected_flags = VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD;
    held_keys = {'W'};
    key(nullptr, VK_RETURN, 1, 0);
    swap_input();
    const auto fly = [](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            clock_ms += 16;
            step(false);
        }
    };
    fly(60);
    CHECK(world.position.y > 30 && world.passable.contains(world.player.lo) && world.frozen.contains(world.player.lo));
    CHECK(world.invincible.contains(world.player.lo) && screen.find("STOP") != std::string::npos);
    CHECK(screen.find("ZOOM") == std::string::npos);

    held_keys.clear();
    clock_ms += 5000;
    bar_expected = false;
    step(false);
    flying = false;
    expected_flags = VH_BLOCK_PAD_NAV;
    toggle();
    step(true);
    CHECK(screen.find("MOVEMENT") != std::string::npos && screen.find("Stop noclip") != std::string::npos);
    for (int i = 0; i < 90; ++i)
        step(true);
    const auto y = world.position.y;
    step(true);
    CHECK(world.position.y - y < 0.001f);
    press(VK_RETURN);
    CHECK(screen.find("Noclip stopped") != std::string::npos && world.passable.empty() && world.frozen.empty());
    toggle();
    step(false);
    fly(100);
    CHECK(world.invincible.empty());
    CHECK(read_settings().find("camera_fov=60\nnoclip_speed=normal\n") != std::string::npos);
}

void test_bodyguards()
{
    world = {};
    world.ground = 29.f;
    crowd = {};
    toggle();
    step(true);
    open("Player");
    open("Bodyguards");
    press(VK_RIGHT);
    CHECK(screen.find("Female security") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("Hiring") != std::string::npos);
    for (int i = 0; i < 10; ++i) {
        clock_ms += 100;
        step(true);
    }
    CHECK(screen.find("Bodyguard hired") != std::string::npos && crowd.people.size() == 1);
    pick("Weapon");
    CHECK(screen.find("Their own") != std::string::npos);
    press(VK_RIGHT);
    pick("Bodyguard god mode");
    press(VK_RETURN);
    for (int i = 0; i < 10; ++i) {
        clock_ms += 300;
        step(true);
    }
    const auto& guard = crowd.people.begin()->second;
    CHECK(guard.invincible && guard.in_hand == 0x5875B5DC && !world.invincible.contains(world.player.lo));
    CHECK(read_settings().find("bodyguard_kind=female_security\nbodyguard_weapon=pistol\nbodyguard_god_mode=1\n") !=
          std::string::npos);
    pick("Heal them");
    press(VK_RETURN);
    CHECK(screen.find("Bodyguards healed") != std::string::npos && guard.health == 200);
    pick("Send them away");
    press(VK_RETURN);
    CHECK(screen.find("Bodyguards sent away") != std::string::npos && crowd.people.empty());
    press(VK_RETURN);
    CHECK(screen.find("Hire a bodyguard first") != std::string::npos);

    pick("Hire");
    press(VK_RETURN);
    for (int i = 0; i < 10; ++i) {
        clock_ms += 100;
        step(true);
    }
    CHECK(crowd.people.size() == 1);
    toggle();
    step(false);
    world.mission = true;
    clock_ms += 600;
    step(false);
    CHECK(crowd.people.begin()->second.let_go);
    world.mission = false;
}

void test_locations()
{
    const auto folder = preferences.parent_path() / "Veyron" / "locations";
    world = {};
    world.position = {9000, 9000, 40};
    world.scene_loaded = true;
    toggle();
    step(true);
    open("Teleport");
    open("Saved locations");
    press(VK_RETURN);
    CHECK(screen.find("Location saved") != std::string::npos && std::filesystem::exists(folder / "Location.json"));
    world.position = {100, 200, 5};
    open("Location");
    press(VK_RETURN);
    CHECK(screen.find("Teleporting") != std::string::npos);
    wait_for("Teleported");
    CHECK(world.position.x == 9000 && world.position.z == 40 && world.frozen.empty());
    toggle();
    step(false);
    std::filesystem::remove_all(folder.parent_path());
}

void test_camera()
{
    world = {};
    world.in_vehicle = true;
    world.car_velocity = {20, 0, 0};
    toggle();
    step(true);
    open("Camera");
    pick("Go to camera");
    press(VK_RETURN);
    CHECK(screen.find("Start the free camera first") != std::string::npos);
    open("Freeze the world");
    CHECK(world.game_speed == 1);
    pick("Start free camera");

    const auto fly = [](int ticks) {
        for (int i = 0; i < ticks; ++i) {
            clock_ms += 16;
            step(false);
        }
    };
    flying = bar_expected = true;
    expected_flags = VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD;
    key(nullptr, VK_RETURN, 1, 0);
    held_keys = {'W', VK_BACK};
    swap_input();
    key(nullptr, 'W', 1, 0);
    step(false);
    CHECK(screen.find("Backspace") != std::string::npos && world.filming && world.focused);
    CHECK(world.game_speed == 0.01f && world.invincible.contains(world.player.lo));
    CHECK(world.frozen.contains(world.vehicle.lo));
    world.car_velocity = {};
    fly(60);
    CHECK(world.cameras.at(0).at.y > 25);
    held_keys.clear();
    clock_ms += 5000;
    bar_expected = false;
    step(false);

    flying = false;
    expected_flags = VH_BLOCK_PAD_NAV;
    toggle();
    step(true);
    CHECK(screen.find("CAMERA") != std::string::npos && screen.find("Stop free camera") != std::string::npos);
    CHECK(world.filming);
    toggle();
    flying = bar_expected = true;
    expected_flags = VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD;
    step(false);
    foreground = false;
    bar_expected = false;
    swap_input();
    CHECK(world.filming);
    foreground = true;
    held_keys.clear();
    bar_expected = true;
    fly(2);
    held_keys = {VK_BACK};
    bar_expected = false;
    swap_input();
    held_keys.clear();
    flying = false;
    expected_flags = VH_BLOCK_PAD_NAV;
    CHECK(!world.filming && world.cameras.empty() && world.frozen.empty() && !world.focused);
    CHECK(world.game_speed == 1 && world.car_velocity.x == 20);
    clock_ms += 300;
    step(false);
    CHECK(world.invincible.empty());
    CHECK(read_settings().find("camera_speed=normal\ncamera_fov=60\n") != std::string::npos);

    world.camera_draws = false;
    toggle();
    step(true);
    open("Camera");
    key(nullptr, VK_RETURN, 1, 0);
    swap_input();
    flying = bar_expected = true;
    expected_flags = VH_BLOCK_PAD_NAV | VH_BLOCK_KEYBOARD;
    step(false);
    fly(30);
    clock_ms += 100;
    bar_expected = false;
    swap_input();
    flying = false;
    expected_flags = VH_BLOCK_PAD_NAV;
    step(true);
    CHECK(screen.find("didn't start the camera") != std::string::npos && world.cameras.empty() && !world.filming);
    toggle();
    step(false);
}

void test_places()
{
    world = {};
    world.position = {-820, 960, 4};
    world.ground = 3.5f;
    world.scene_loaded = true;
    toggle();
    step(true);
    open("Teleport");
    open("Places");
    open("Shops");
    CHECK(chosen == "XYZ Market" && screen.find("40 m") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("Teleporting") != std::string::npos && world.scene_active);
    wait_for("Teleported");
    CHECK(world.position.x == -780.9f && world.position.z == 4.1f);

    const auto leave = [] {
        world.position = {-820, 960, 4};
        world.scene_loaded = false;
        press(VK_RETURN);
        CHECK(screen.find("Teleporting") != std::string::npos && !world.frozen.empty());
    };
    leave();
    clock_ms += 800;
    step(true);
    clock_ms += 800;
    render(true);
    world.scene_loaded = true;
    wait_for("Teleported");
    CHECK(world.position.x == -780.9f && world.frozen.empty());

    leave();
    foreground = false;
    step(false);
    CHECK(!world.frozen.empty());
    world.scene_loaded = true;
    for (int i = 0; i < 4; ++i)
        step(false);
    CHECK(world.position.x == -780.9f && world.frozen.empty() && !world.focused);
    foreground = true;

    toggle();
    step(true);
    open("Teleport");
    open("Places");
    open("Shops");
    leave();
    toggle();
    step(false);
    CHECK(world.position.x == -820 && world.frozen.empty() && !world.scene_active);

    toggle();
    step(true);
    open("World");
    pick("Reveal map");
    press(VK_RETURN);
    CHECK(screen.find("Can't be undone") != std::string::npos && !world.cleared_points);
    press(VK_RETURN);
    toggle();
    step(false);
    for (int i = 0; i < 10000 && !world.fog_updated; ++i)
        step(false);
    CHECK(world.fog_updated);
}

}

namespace {

struct Painter {
    int marks = 0;
    std::function<void()> interrupt;
};

void paint(Painter& painter)
{
    vise_draw_api_v1 draw{};
    draw.size = sizeof(draw);
    draw.ctx = &painter;
    draw.viewport_width = 1920;
    draw.viewport_height = 1080;
    draw.draw_line = [](void*, float, float, float, float, float, float, float, float, float) {};
    draw.draw_rect = [](void* ctx, float, float, float, float, float, float, float, float, float) {
        auto& current = *static_cast<Painter*>(ctx);
        ++current.marks;
        if (const auto interrupt = std::exchange(current.interrupt, {}))
            interrupt();
    };
    draw.draw_text_px = [](void* ctx, float, float, vise_str_view_t, float, int32_t,
                           float, float, float, float, int32_t) { ++static_cast<Painter*>(ctx)->marks; };
    if (on_menu_thread)
        draw.create_canvas = [](void*, uint32_t, uint32_t) -> uint32_t {
            CHECK(!"VISE Menu's overlay has no canvases");
            return 0;
        };
    hud(nullptr, &draw);
}

int menu_marks()
{
    Painter painter;
    std::thread([&] {
        on_menu_thread = true;
        paint(painter);
    }).join();
    return painter.marks;
}

void test_two_overlays()
{
    clock_ms += 6000;
    step(false);
    toggle();
    step(true);
    Painter first, second;
    first.interrupt = [&] { std::thread([&] { paint(second); }).join(); };
    paint(first);
    CHECK(first.marks > 0 && second.marks == 0);
    CHECK(menu_marks() == 0);
    step(true);

    clock_ms += 600;
    CHECK(menu_marks() == 0);
    swap_input();
    toggle();
    CHECK(menu_marks() == 0);
    swap_input();
    CHECK(menu_marks() > 0);
    step(true);
    CHECK(menu_marks() == 0);
    toggle();
    step(false);
}

}

namespace veyron {
MenuButtons menu_buttons() noexcept
{
    if (!bridge_available)
        return {};
    return {
        [](std::uint32_t flags) {
            CHECK(in_tick && (swapping || (flags == expected_flags && !pad_blocked)));
            pad_blocked = true;
        },
        [](int vk) { CHECK(in_tick && (blocked_keys.insert(vk).second || swapping)); }
    };
}
std::filesystem::path settings_path() { return preferences; }
bool focused() noexcept { return foreground; }
std::uint64_t now_ms() noexcept { return clock_ms; }
bool uses_miles() noexcept { return false; }
bool thread_started_by(const wchar_t* module) noexcept
{
    return std::wstring_view(module) == L"vise-menu.asi" && on_menu_thread;
}
bool key_held(int name) noexcept { return held_keys.contains(name); }
std::optional<std::string> clipboard_text() { return clipboard; }
bool copy_text(std::string_view text)
{
    clipboard = text;
    return true;
}
bool open_folder(const std::filesystem::path& folder)
{
    shown = folder;
    return true;
}
bool show_file(const std::filesystem::path& file)
{
    shown = file;
    return true;
}
Gamepad read_gamepad() noexcept
{
    CHECK(in_tick);
    reading_controller = true;
    ++polls;
    return pad;
}
void release_gamepad() noexcept
{
    reading_controller = false;
}
}

int main()
{
    const auto directory = std::filesystem::temp_directory_path() /
        ("Veyron-test-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
    CHECK(std::filesystem::create_directory(directory));
    preferences = directory / "Veyron.ini";
    auto host = make_host();
    vise_plugin_info_v1 info{};
    host.abi_minor = 9;
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_ABI_MISMATCH);
    host.abi_minor = 10;
    for (auto capability : {"keyboard", "overlay_draw", "script_tick", "natives"}) {
        missing = capability;
        CHECK(vise_plugin_init(&host, &info) == VISE_ERR_NOT_SUPPORTED);
    }
    missing = {};
    build = "unknown";
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_NOT_SUPPORTED);
    build = "1.0.2.1";
    host.register_key = nullptr;
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_NOT_SUPPORTED);
    CHECK(!tick && !hud && !key);

    host = make_host();
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    CHECK(info.abi_major == 1 && info.abi_minor == 10);
    CHECK(vise::view(info.name) == "Veyron" && tick && hud && key);
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_ALREADY_REGISTERED);
    pad = {1, veyron::Prompts::xbox, 0, 0, true, true};
    step(false);
    CHECK(polls == 0);
    CHECK(read_settings().find("menu_key=F3\n") != std::string::npos);
    pad = {};
    hud(nullptr, nullptr);
    toggle();
    step(false);
    key(nullptr, VK_F4, 1, 0);
    key(nullptr, VK_INSERT, 1, 0);
    key(nullptr, VK_F3, 1, VISE_KEY_MOD_ALT);
    step(false);
    key(nullptr, VK_F3, 1, VISE_KEY_MOD_SHIFT);
    render(false);
    step(true);
    key(nullptr, VK_F3, 1, VISE_KEY_MOD_REPEAT);
    key(nullptr, VK_F3, 0, 0);
    step(true);
    toggle();
    step(false);
    CHECK(!reading_controller);

    pad = {1, veyron::Prompts::playstation};
    toggle();
    step(true);
    pad.y = -32767;
    step(true);
    CHECK(screen.find("1  /  11") != std::string::npos);
    step(true);
    pad = {};
    fail_controls = true;
    press(VK_DOWN);
    CHECK(screen.find("2  /  11") != std::string::npos);
    fail_controls = false;
    step(true);
    toggle();
    step(false);

    toggle();
    step(true);
    menu_open = true;
    step(false);
    CHECK(!reading_controller);
    toggle();
    step(false);
    menu_open = false;
    step(false);

    toggle();
    step(true);
    foreground = false;
    render(false);
    foreground = true;
    step(false);
    toggle();
    step(true);
    foreground = false;
    step(false);
    foreground = true;
    step(false);

    toggle();
    step(true);
    clock_ms += 1000;
    step(false);
    toggle();
    step(true);
    clock_ms += 300;
    render(true);
    clock_ms += 300;
    render(false);
    step(false);
    toggle();
    step(true);
    hud(nullptr, nullptr);
    step(false);

    pad = {1, veyron::Prompts::xbox, 0, 0, true};
    toggle();
    step(true);
    CHECK(screen.find("Weapons") != std::string::npos && screen.find("Vehicle") != std::string::npos);
    CHECK(screen.find("A\n") != std::string::npos);
    step(true);
    CHECK(screen.find("Weapons") != std::string::npos);
    pad.select = false;
    for (int i = 0; i < 7; ++i) {
        pad.y = 32767;
        step(true);
        pad.y = 0;
        step(true);
    }
    pad.select = true;
    step(true);
    step(true);
    CHECK(screen.find("UI scale") != std::string::npos && screen.find("100%") != std::string::npos);
    pad.select = false;
    pad.x = 9000;
    step(true);
    CHECK(screen.find("100%") != std::string::npos);
    pad.x = 23000;
    step(true);
    CHECK(screen.find("105%") != std::string::npos);
    clock_ms += 300;
    step(true);
    CHECK(screen.find("105%") != std::string::npos);
    clock_ms += 60;
    pad.x = 12000;
    step(true);
    CHECK(screen.find("110%") != std::string::npos);
    pad.x = 0;
    pad.y = 32767;
    step(true);
    CHECK(screen.find("95%") != std::string::npos);
    pad.y = 0;
    pad.x = -32767;
    step(true);
    CHECK(screen.find("90%") != std::string::npos);
    pad = {};
    step(true);
    CHECK(screen.find("Backspace") != std::string::npos);
    pad = {2, veyron::Prompts::playstation, 0, 0, false, true};
    step(true);
    CHECK(screen.find("BACK") != std::string::npos && screen.find("Backspace") == std::string::npos);
    pad.back = false;
    step(true);
    key(nullptr, VK_DOWN, 1, 0);
    step(true);
    key(nullptr, VK_DOWN, 1, 0);
    step(true);
    CHECK(screen.find("Vehicle photos") != std::string::npos && screen.find("TURN OFF") != std::string::npos);
    key(nullptr, VK_DOWN, 1, 0);
    step(true);
    CHECK(screen.find("Check for updates") != std::string::npos && screen.find("TURN OFF") != std::string::npos);
    key(nullptr, VK_DOWN, 1, 0);
    step(true);
    CHECK(screen.find("Enter") != std::string::npos && screen.find("RESTORE") != std::string::npos);
    pad.select = true;
    step(true);
    pad.select = false;
    step(true);
    for (int i = 0; i < 5; ++i) {
        key(nullptr, VK_UP, 1, 0);
        step(true);
    }
    CHECK(screen.find("100%") != std::string::npos && screen.find("95%") != std::string::npos);
    pad.back = true;
    step(true);
    step(true);
    CHECK(screen.find("Settings") != std::string::npos);
    pad.back = false;
    step(true);
    pad.back = true;
    step(false);
    step(false);
    pad = {3, veyron::Prompts::nintendo};
    toggle();
    step(true);
    CHECK(screen.find("B\n") != std::string::npos);
    for (int i = 0; i < 2; ++i) {
        pad.y = -32767;
        step(true);
        pad.y = 0;
        step(true);
    }
    pad.select = true;
    step(false);
    step(false);

    pad = {1, veyron::Prompts::xbox, 0, 32767};
    toggle();
    step(true);
    clock_ms += 400;
    step(true);
    CHECK(screen.find("2  /  11") != std::string::npos);
    pad.y = 0;
    step(true);
    for (int i = 0; i < 7; ++i) {
        pad.y = 32767;
        step(true);
        pad.y = 0;
        step(true);
    }
    pad.select = true;
    step(true);
    CHECK(screen.find("UI scale") != std::string::npos);
    pad.select = false;
    pad.back = true;
    step(true);
    CHECK(screen.find("Settings") != std::string::npos);
    pad.back = false;
    step(true);
    pad.back = true;
    step(false);
    step(false);

    pad = {};
    test_tools();
    test_spawning();
    test_arsenal();
    test_driving();
    test_animation();
    test_menu_search();
    test_profiles();
    test_last_car();
    test_speedometer();
    test_garage();
    test_outfits();
    test_noclip();
    test_bodyguards();
    test_locations();
    test_camera();
    test_places();
    test_two_overlays();
    toggle();
    step(true);
    press(VK_UP);
    press(VK_UP);
    press(VK_UP);
    press(VK_RETURN);
    CHECK(screen.find("Navigate") != std::string::npos);
    CHECK(screen.find("Open menu") != std::string::npos);
    press(VK_UP);
    CHECK(screen.find("Open menu") == std::string::npos);
    CHECK(screen.find("Close menu") != std::string::npos);
    press(VK_BACK);
    press(VK_RETURN);
    CHECK(screen.find("Navigate") != std::string::npos);
    press(VK_BACK);
    press(VK_UP);
    press(VK_RETURN);
    press(VK_RIGHT);
    press(VK_DOWN);
    press(VK_LEFT);
    toggle();
    step(false);
    CHECK(std::filesystem::exists(preferences));
    vise_plugin_shutdown(&host);
    CHECK(!reading_controller);
    CHECK(!tick && !key && !hud);
    bridge_available = false;
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    toggle();
    step(true);
    open("Settings");
    CHECK(screen.find("105%") != std::string::npos && screen.find("90%") != std::string::npos);
    press(VK_UP);
    press(VK_RETURN);
    press(VK_DOWN);
    CHECK(screen.find("100%") != std::string::npos && screen.find("95%") != std::string::npos);
    vise_plugin_shutdown(&host);
    std::ifstream saved(preferences);
    const std::string content{std::istreambuf_iterator<char>(saved), {}};
    CHECK(content.find("scale=100") != std::string::npos && content.find("opacity=95") != std::string::npos);
    saved.close();
    std::ofstream(preferences) << "[Veyron]\nscale=120\nopacity=invalid\n";
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    toggle();
    step(true);
    open("Settings");
    CHECK(screen.find("100%") != std::string::npos && screen.find("95%") != std::string::npos);
    const auto locked = CreateFileW(preferences.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    CHECK(locked != INVALID_HANDLE_VALUE);
    press(VK_RIGHT);
    clock_ms += 360;
    step(true);
    CHECK(screen.find("Save failed") != std::string::npos);
    CHECK(screen.find("105%") != std::string::npos);
    CHECK(CloseHandle(locked));
    press(VK_RIGHT);
    clock_ms += 360;
    step(true);
    CHECK(screen.find("Save failed") == std::string::npos);
    CHECK(screen.find("110%") != std::string::npos);
    vise_plugin_shutdown(&host);
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    toggle();
    step(true);
    open("Settings");
    CHECK(screen.find("110%") != std::string::npos);
    vise_plugin_shutdown(&host);

    world = {};
    std::ofstream(preferences) << "[Veyron]\nscale=100\nopacity=95\nremember_toggles=1\ntoggles=god_mode,infinite_stamina,no_reload\nrun_speed=175\n"
                                  "damage=10\nspecial_ammo=fire\nwind=7\ntraffic=300\npeople=0\n";
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    CHECK(world.invincible.contains(world.player.lo) && world.stamina.contains(world.player.lo));
    CHECK(world.fast_legs.contains(world.player.lo) && world.full_clips.contains(world.player.lo));
    CHECK(world.damage[world.player.lo] == 10 && world.fire_ammo && world.wind < 0);
    CHECK(world.traffic == 3 && world.people == 0);
    toggle();
    step(true);
    open("Settings");
    press(VK_DOWN);
    press(VK_DOWN);
    CHECK(screen.find("Remember toggles") != std::string::npos && screen.find("TURN OFF") != std::string::npos);
    press(VK_RETURN);
    CHECK(screen.find("TURN ON") != std::string::npos);
    toggle();
    step(false);
    CHECK(read_settings().find("remember_toggles=0\ntoggles=\nrun_speed=100\ndamage=1\nspecial_ammo=off\nwind=0\n"
                               "traffic=100\npeople=100\n") != std::string::npos);
    CHECK(world.invincible.contains(world.player.lo));
    vise_plugin_shutdown(&host);
    world = {};
    std::ofstream(preferences) << "[Veyron]\nscale=100\nopacity=95\nremember_toggles=0\ntoggles=god_mode\n";
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    clock_ms += 300;
    step(false);
    CHECK(world.invincible.empty() && world.calls == 0);
    vise_plugin_shutdown(&host);
    std::ofstream(preferences) << "[Veyron]\nscale=100\nopacity=95\nremember_toggles=1\ntoggles=reveal_map,god_mode\n";
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    CHECK(world.invincible.contains(world.player.lo));
    vise_plugin_shutdown(&host);
    std::ofstream(preferences) << "[Veyron]\nscale=105\nopacity=95\nmenu_key=PageDown\n";
    bridge_available = true;
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    toggle();
    step(false);
    opener = VK_NEXT;
    toggle();
    step(true);
    open("Settings");
    press(VK_UP);
    press(VK_RETURN);
    press(VK_DOWN);
    CHECK(screen.find("100%") != std::string::npos);
    press(VK_BACK);
    open("Controls");
    pick("Close menu");
    CHECK(screen.find("PageDown / Backspace") != std::string::npos && screen.find("F3") == std::string::npos);
    toggle();
    step(false);
    CHECK(read_settings().find("menu_key=PageDown\n") != std::string::npos);
    vise_plugin_shutdown(&host);
    CHECK(std::filesystem::remove(preferences));
    CHECK(std::filesystem::remove(directory));
    CHECK(!tick && !key && !hud);
}
