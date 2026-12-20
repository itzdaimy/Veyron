#include "input/gamepad.hpp"
#include "platform/platform.hpp"

#include <vise_game.hpp>
#include <vise_natives.hpp>
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <string_view>

VISE_PLUGIN_ENTRY(const vise_host_api_v1*, vise_plugin_info_v1*);
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*);

namespace {

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

bool foreground = true;
std::uint64_t clock_ms = 1000;
bool menu_open = false;
bool pad_failure = false;
bool in_tick = false;
std::set<std::pair<int, unsigned>> disabled;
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
std::filesystem::path preferences;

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
    host.resolve_native_name = [](void*, vise_str_view_t name, uint64_t* hash) {
        CHECK(vise::view(name) == "PAD::DISABLE_CONTROL_ACTION");
        *hash = vise::natives::PAD::DISABLE_CONTROL_ACTION;
        return VISE_OK;
    };
    host.is_menu_open = [](void*, int32_t* open) {
        *open = menu_open;
        return VISE_OK;
    };
    host.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) {
        CHECK(in_tick && hash == vise::natives::PAD::DISABLE_CONTROL_ACTION);
        CHECK(call->arg_count == 3 && call->args[2] == 1);
        CHECK(call->args[0] == 0 || call->args[0] == 2);
        CHECK(disabled.emplace(static_cast<int>(call->args[0]), static_cast<unsigned>(call->args[1])).second);
        return pad_failure ? VISE_ERR_UNAVAILABLE : VISE_OK;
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

void render(bool visible)
{
    vise_draw_api_v1 draw{};
    draw.size = sizeof(draw);
    draw.viewport_width = 1920;
    draw.viewport_height = 1080;
    draw.draw_line = [](void*, float, float, float, float, float, float, float, float, float) {};
    draw.draw_rect = [](void*, float x, float y, float w, float h, float, float, float, float, float) {
        CHECK(x >= 0 && y > 115 && x + w < 550 && y + h < 700);
        ++rectangles;
    };
    draw.draw_text_px = [](void*, float, float, vise_str_view_t text, float, int32_t,
                           float, float, float, float, int32_t) {
        CHECK(!vise::view(text).empty());
        screen.append(vise::view(text));
        screen += '\n';
        ++labels;
    };
    rectangles = labels = 0;
    screen.clear();
    hud(nullptr, &draw);
    CHECK(visible ? rectangles > 0 && labels > 0 : rectangles == 0 && labels == 0);
}

void step(bool capture, bool closing = false)
{
    disabled.clear();
    in_tick = true;
    tick(nullptr, 1.0 / 60.0);
    in_tick = false;
    if (capture) {
        for (auto action : {"INPUT_MOVE_LR", "INPUT_LOOK_UD", "INPUT_ATTACK", "INPUT_VEH_BRAKE",
                            "INPUT_VEH_ACCELERATE", "INPUT_VEH_MOVE_LR", "INPUT_VEH_EXIT"}) {
            for (int group : {0, 2})
                CHECK(disabled.contains({group, vise::game::joaat32(action)}));
        }
    } else {
        CHECK(disabled.empty());
    }
    render(capture && !closing);
}

void toggle()
{
    key(nullptr, VK_F3, 1, 0);
    key(nullptr, VK_F3, 0, 0);
}

}

namespace veyron {
std::filesystem::path settings_path() { return preferences; }
bool focused() noexcept { return foreground; }
std::uint64_t now_ms() noexcept { return clock_ms; }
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
    --host.abi_minor;
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_ABI_MISMATCH);
    ++host.abi_minor;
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
    CHECK(vise::view(info.name) == "Veyron" && tick && hud && key);
    CHECK(vise_plugin_init(&host, &info) == VISE_ERR_ALREADY_REGISTERED);
    pad = {1, veyron::Prompts::xbox, 0, 0, true, true};
    step(false);
    CHECK(polls == 0);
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

    toggle();
    pad_failure = true;
    disabled.clear();
    in_tick = true;
    tick(nullptr, 0.016);
    in_tick = false;
    CHECK(disabled.size() == 1);
    pad_failure = false;
    step(false);

    pad = {1, veyron::Prompts::xbox, 0, 0, true};
    toggle();
    step(true);
    CHECK(screen.find("Settings") != std::string::npos && screen.find("Controls") != std::string::npos);
    CHECK(screen.find("A\n") != std::string::npos);
    step(true);
    CHECK(screen.find("Settings") != std::string::npos);
    pad.select = false;
    step(true);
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
    CHECK(screen.find("Enter") != std::string::npos);
    pad.select = true;
    step(true);
    CHECK(screen.find("100%") != std::string::npos && screen.find("95%") != std::string::npos);
    pad.select = false;
    pad.back = true;
    step(true);
    step(true);
    CHECK(screen.find("Settings") != std::string::npos);
    pad.back = false;
    step(true);
    pad.back = true;
    step(true, true);
    step(false);
    pad = {3, veyron::Prompts::nintendo};
    toggle();
    step(true);
    CHECK(screen.find("B\n") != std::string::npos);
    pad.y = -32767;
    step(true);
    pad.y = 0;
    pad.select = true;
    step(true, true);
    step(false);

    pad = {1, veyron::Prompts::xbox, 0, 32767};
    toggle();
    step(true);
    clock_ms += 400;
    step(true);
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
    step(true, true);
    step(false);

    pad = {};
    const auto press = [](unsigned vk) {
        key(nullptr, vk, 1, 0);
        key(nullptr, vk, 0, 0);
        step(true);
    };
    toggle();
    step(true);
    press(VK_DOWN);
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
    CHECK(vise_plugin_init(&host, &info) == VISE_OK);
    step(false);
    toggle();
    step(true);
    press(VK_RETURN);
    CHECK(screen.find("105%") != std::string::npos && screen.find("90%") != std::string::npos);
    press(VK_UP);
    press(VK_RETURN);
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
    press(VK_RETURN);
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
    press(VK_RETURN);
    CHECK(screen.find("110%") != std::string::npos);
    vise_plugin_shutdown(&host);
    CHECK(std::filesystem::remove(preferences));
    CHECK(std::filesystem::remove(directory));
    CHECK(!tick && !key && !hud);
}
