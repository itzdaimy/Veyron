#include "controls.hpp"
#include "gameplay/toggles.hpp"
#include "gameplay/tools.hpp"
#include "gameplay/vehicle/spawn/spawner.hpp"
#include "input/dualsense.hpp"
#include "input/gamepad.hpp"
#include "menu/overlay.hpp"
#include "platform/platform.hpp"

#include <windows.h>

#include <array>
#include <atomic>
#include <cstdio>
#include <mutex>

static_assert(VISE_ABI_MAJOR == 1 && VISE_ABI_MINOR == 10);

namespace {

using veyron::Action;
using veyron::Command;
using veyron::Prompts;
using veyron::ToolResult;

enum class Panel { closed, requested, visible };

struct Session {
    vise::Host host;
    vise_handle_t tick{}, hud{}, key{};
    bool offline = false;
    bool first_tick = true;
    veyron::Menu menu;
    veyron::Gameplay gameplay;
    veyron::Toggles toggles;
    veyron::Spawner spawner;
    veyron::Navigation navigation;
    veyron::MenuButtons buttons;
    bool warned_controls = false;
    std::uint64_t pad_id = 0;
    bool polling = false;
    std::uint64_t save_at = 0;
};

class TypedLetters {
public:
    void push(char letter) noexcept
    {
        std::lock_guard guard(lock);
        if (count < letters.size())
            letters[count++] = letter;
    }

    void clear() noexcept
    {
        std::lock_guard guard(lock);
        count = 0;
    }

    template <typename Use>
    void drain(Use&& use) noexcept
    {
        std::array<char, 32> taken;
        std::size_t taken_count = 0;
        {
            std::lock_guard guard(lock);
            taken = letters;
            taken_count = count;
            count = 0;
        }
        for (std::size_t i = 0; i < taken_count; ++i)
            use(taken[i]);
    }

private:
    std::mutex lock;
    std::array<char, 32> letters{};
    std::size_t count = 0;
};

Session session;
TypedLetters typed;
std::atomic<bool> typing{false};
std::atomic<Panel> panel{Panel::closed};
std::atomic<veyron::Menu> display{};
veyron::Overlay overlay;
std::atomic<Action> keyboard{Action::none};
std::atomic<std::uint64_t> last_frame{0};
std::atomic<std::uint64_t> last_tick{0};
constexpr std::uint64_t frame_timeout_ms = 500;

char letter_for(std::uint32_t key, std::uint32_t modifiers) noexcept
{
    const bool shift = (modifiers & VISE_KEY_MOD_SHIFT) != 0;
    if (key >= 'A' && key <= 'Z')
        return static_cast<char>(shift ? key : key - 'A' + 'a');
    if (key >= VK_NUMPAD0 && key <= VK_NUMPAD9)
        return static_cast<char>('0' + key - VK_NUMPAD0);
    if (shift)
        return 0;
    if (key >= '0' && key <= '9')
        return static_cast<char>(key);
    switch (key) {
    case VK_SPACE: return ' ';
    case VK_OEM_7: return '\'';
    case VK_OEM_MINUS: return '-';
    default: return 0;
    }
}

void VISE_CALL on_key(void*, std::uint32_t key, std::int32_t down, std::uint32_t modifiers)
{
    if (!down || (modifiers & VISE_KEY_MOD_ALT))
        return;

    const bool repeat = (modifiers & VISE_KEY_MOD_REPEAT) != 0;
    if (key == VK_F3 && !repeat) {
        Panel expected = Panel::closed;
        if (!veyron::focused() || !panel.compare_exchange_strong(expected, Panel::requested))
            panel = Panel::closed;
        return;
    }
    if (panel != Panel::visible)
        return;
    if (typing) {
        if (key == VK_BACK) {
            typed.push(repeat ? veyron::erase_only : '\b');
            return;
        }
        if (const char letter = letter_for(key, modifiers)) {
            typed.push(letter);
            return;
        }
    }
    switch (key) {
    case VK_UP: keyboard = Action::up; break;
    case VK_DOWN: keyboard = Action::down; break;
    case VK_LEFT: keyboard = Action::left; break;
    case VK_RIGHT: keyboard = Action::right; break;
    case VK_RETURN: if (!repeat) keyboard = Action::select; break;
    case VK_BACK: if (!repeat) keyboard = Action::back; break;
    case veyron::pin_key: if (!repeat) keyboard = Action::pin; break;
    }
}

void VISE_CALL on_hud(void*, const vise_draw_api_v1* draw)
{
    if (!veyron::drawable(draw)) {
        last_frame = 0;
        panel = Panel::closed;
        return;
    }

    const auto state = panel.load();
    const auto tick_time = last_tick.load();
    const auto now = veyron::now_ms();
    const auto previous = last_frame.exchange(now);
    if (state == Panel::closed) {
        overlay.hide(*draw);
        return;
    }
    if (!veyron::focused() || (previous && now - previous > frame_timeout_ms) ||
        (state == Panel::visible && now - tick_time > frame_timeout_ms)) {
        panel = Panel::closed;
        overlay.hide(*draw);
        return;
    }
    if (state == Panel::visible && panel == Panel::visible)
        overlay.draw(*draw, display.load(), now);
}

bool navigate(bool opening)
{
    session.polling = true;
    const auto pad = veyron::read_gamepad();
    auto& menu = session.menu;
    if (opening) {
        session.navigation = {};
        menu.home();
        keyboard = Action::none;
        typed.clear();
    }
    if (opening || pad.id != session.pad_id) {
        menu.prompts = pad.id ? pad.prompts : Prompts::keyboard;
        session.pad_id = pad.id;
        if (pad.id == veyron::dualsense_id)
            session.host.log(VISE_LOG_INFO, "Veyron: DualSense HID input active");
        else if (pad.id)
            session.host.log(VISE_LOG_INFO, "Veyron: SDL or XInput controller active");
        else if (!opening)
            session.host.log(VISE_LOG_INFO, "Veyron: controller disconnected");
    }

    const auto controller = session.navigation.poll(pad, veyron::now_ms());
    const auto key = keyboard.exchange(Action::none);
    if (key != Action::none)
        menu.prompts = Prompts::keyboard;
    else if (controller != Action::none)
        menu.prompts = pad.prompts;

    typed.drain([&](char letter) { menu.type(letter); });
    const auto previous = menu.preferences;
    const auto action = key != Action::none ? key : controller;
    const auto now = veyron::now_ms();
    const bool pending = session.gameplay.pending();
    if (action == Action::back || panel != Panel::visible)
        session.gameplay.cancel(session.host);
    else if (pending)
        menu.result = session.gameplay.update(session.host, now);
    const auto command = menu.handle(action);
    bool keep_open = true;
    switch (command.kind) {
    case Command::Kind::none:
        break;
    case Command::Kind::close:
        keep_open = false;
        break;
    case Command::Kind::tool:
        if (!pending)
            menu.result = session.gameplay.run(session.host, command.tool, command.choice, now);
        break;
    case Command::Kind::spawn:
        menu.spawned = command.vehicle;
        menu.result = session.spawner.request(session.host, command.vehicle, menu.preferences.spawn_options, now);
        break;
    }
    menu.progress = static_cast<std::uint8_t>(menu.result == ToolResult::spawning ? session.spawner.progress()
                                                                                  : session.gameplay.progress());
    typing = menu.typing();
    if (menu.preferences != previous)
        session.save_at = now + 350;
    display = menu;
    return keep_open;
}

void update_panel()
{
    const auto frame = last_frame.load();
    std::int32_t menu_open = 0;
    if (!frame || veyron::now_ms() - frame > frame_timeout_ms || !veyron::focused() ||
        session.host.is_menu_open(&menu_open) != VISE_OK || menu_open) {
        panel = Panel::closed;
        return;
    }

    const auto& menu = session.menu;
    const bool opening = panel == Panel::requested;
    const bool car_list = !opening && menu.car_list();
    session.buttons.capture(!opening && menu.typing() ? veyron::Capture::typing
                            : car_list ? veyron::Capture::car_list : veyron::Capture::menu);
    if (veyron::suppress_menu_actions(session.host, car_list) != VISE_OK && !session.warned_controls) {
        session.warned_controls = true;
        session.host.log(VISE_LOG_WARN, "Veyron: some menu inputs may also trigger game actions");
    }
    if (!navigate(panel == Panel::requested)) {
        panel = Panel::closed;
        return;
    }
    last_tick = veyron::now_ms();
    Panel pending = Panel::requested;
    if (panel.compare_exchange_strong(pending, Panel::visible))
        session.host.log(VISE_LOG_INFO, "Veyron: menu opened");
}

void save_changes()
{
    if (!session.save_at)
        return;
    session.save_at = 0;
    session.menu.save_failed = !veyron::save_preferences(session.menu.preferences);
    if (session.menu.save_failed)
        session.host.log(VISE_LOG_WARN, "Veyron: could not save Veyron.ini, keeping changes for this session");
    display = session.menu;
}

void VISE_CALL on_tick(void*, double)
{
    if (session.offline) {
        if (session.first_tick) {
            session.host.log(VISE_LOG_INFO, "Veyron: offline tick received");
            session.first_tick = false;
        }
        return;
    }
    if (panel != Panel::closed)
        update_panel();
    if (panel == Panel::closed && session.polling) {
        session.gameplay.cancel(session.host);
        veyron::release_gamepad();
        session.polling = false;
        typing = false;
        typed.clear();
    }
    if (const auto spawn = session.spawner.update(session.host, veyron::now_ms()); spawn != ToolResult::none) {
        auto& menu = session.menu;
        if (spawn == ToolResult::spawned) {
            menu.preferences.recent.push_front(session.spawner.vehicle());
            session.save_at = veyron::now_ms() + 350;
        }
        menu.spawned = session.spawner.vehicle();
        menu.result = spawn;
        menu.progress = 0;
        display = menu;
    } else if (session.menu.result == ToolResult::spawning) {
        session.menu.progress = static_cast<std::uint8_t>(session.spawner.progress());
        display = session.menu;
    }
    session.toggles.update(session.host, session.menu.preferences.toggles, veyron::now_ms());
    if (session.save_at && (panel == Panel::closed || veyron::now_ms() >= session.save_at))
        save_changes();
}

void stop()
{
    panel = Panel::closed;
    if (vise_handle_valid(session.key))
        session.host.unregister_key(session.key);
    if (vise_handle_valid(session.hud))
        session.host.unregister_hud(session.hud);
    if (vise_handle_valid(session.tick))
        session.host.unregister_tick(session.tick);
    if (session.polling)
        veyron::release_gamepad();
    save_changes();
    overlay = {};
    last_frame = 0;
    last_tick = 0;
    session = {};
}

vise_status_t start(vise::Host host)
{
    const auto* api = host.get();
    if (!api->unregister_tick || !host.has_capability("script_tick"))
        return VISE_ERR_NOT_SUPPORTED;

    session.offline = !host.has_capability("target_image") && !host.has_overlay_draw() && !host.has_natives();
    if (!session.offline) {
        if (!host.has_overlay_draw() || !host.has_keyboard() || !host.has_natives() ||
            !api->unregister_hud || !api->unregister_key || !api->is_menu_open || !api->invoke_native) {
            host.log(VISE_LOG_ERROR, "Veyron: live mode requires overlay_draw, keyboard, menu state and natives");
            return VISE_ERR_NOT_SUPPORTED;
        }

        vise_target_image_info_v1 target{};
        if (host.target_image(&target) != VISE_OK || vise::view(target.build) != vise::natives::kBuild) {
            host.log(VISE_LOG_ERROR, "Veyron: expected GTA VI build 1.0.2.1");
            return VISE_ERR_NOT_SUPPORTED;
        }
    }

    if (auto result = host.register_tick(on_tick, nullptr, &session.tick); result != VISE_OK)
        return result;
    if (!session.offline) {
        session.buttons = veyron::menu_buttons();
        std::filesystem::path banner;
        try {
            const auto directory = veyron::settings_path().parent_path();
            if (!directory.empty())
                banner = directory / L"Veyron" / L"banner.png";
        } catch (...) {
            host.log(VISE_LOG_WARN, "Veyron: could not locate banner.png");
        }
        overlay = veyron::Overlay(banner);
        if (auto result = host.register_hud(on_hud, nullptr, &session.hud); result != VISE_OK)
            return result;
        if (auto result = host.register_key(on_key, nullptr, &session.key); result != VISE_OK)
            return result;
        session.menu.preferences = veyron::load_preferences();
    }
    return VISE_OK;
}

}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* api, vise_plugin_info_v1* info)
{
    const vise::Host host(api);
    if (const auto status = host.check(); status != VISE_OK) {
        if (api && api->size >= sizeof(*api) && api->abi_major == VISE_ABI_MAJOR)
            host.log(VISE_LOG_ERROR, "Veyron: incompatible host, requires VISE ABI 1.10");
        return status;
    }
    if (session.host)
        return VISE_ERR_ALREADY_REGISTERED;
    if (const auto status = vise::fill_info(info, "Veyron", VEYRON_VERSION, "Daimy"); status != VISE_OK)
        return status;

    session.host = host;
    if (const auto status = start(host); status != VISE_OK) {
        char message[128];
        std::snprintf(message, sizeof(message), "Veyron: startup failed (%s)", vise_status_name(status));
        host.log(VISE_LOG_ERROR, message);
        stop();
        return status;
    }
    host.log(VISE_LOG_INFO, session.offline
        ? "Veyron: offline host, ABI 1.10, tick only"
        : "Veyron: ready, v" VEYRON_VERSION ", ABI 1.10, GTA VI 1.0.2.1, closed (F3)");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* api)
{
    if (!api || session.host.get() != api)
        return;
    stop();
    vise::Host(api).log(VISE_LOG_INFO, "Veyron: shutdown");
}
