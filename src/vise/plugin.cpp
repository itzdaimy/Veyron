#include "bodyguards.hpp"
#include "controls.hpp"
#include "garage.hpp"
#include "locations.hpp"
#include "outfits.hpp"
#include "profiles.hpp"
#include "gameplay/camera/free_camera.hpp"
#include "gameplay/law/record/record.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/animations/performer.hpp"
#include "gameplay/player/bodyguards/squad.hpp"
#include "gameplay/player/money/money.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/player/movement/movement.hpp"
#include "gameplay/player/movement/noclip.hpp"
#include "gameplay/toggles.hpp"
#include "gameplay/tools.hpp"
#include "gameplay/vehicle/autopilot/autopilot.hpp"
#include "gameplay/vehicle/current.hpp"
#include "gameplay/vehicle/customize/appearance.hpp"
#include "gameplay/vehicle/customize/lights.hpp"
#include "gameplay/vehicle/customize/plate/plate.hpp"
#include "gameplay/vehicle/garage/saved/valet.hpp"
#include "gameplay/vehicle/spawn/spawner.hpp"
#include "gameplay/vehicle/speed/speed.hpp"
#include "gameplay/vehicle/tuning/tuning.hpp"
#include "gameplay/weapons/ammo.hpp"
#include "gameplay/weapons/armory.hpp"
#include "gameplay/weapons/weapons.hpp"
#include "gameplay/world/effects.hpp"
#include "gameplay/world/map/reveal.hpp"
#include "input/dualsense.hpp"
#include "input/flight.hpp"
#include "input/gamepad.hpp"
#include "input/menu_key.hpp"
#include "menu/camera_bar/camera_bar.hpp"
#include "menu/overlay.hpp"
#include "menu/speedometer/speedometer.hpp"
#include "platform/platform.hpp"
#include "preview/store/store.hpp"
#include "update/updater.hpp"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string_view>
#include <utility>

static_assert(VISE_ABI_MAJOR == VEYRON_VISE_ABI_MAJOR && VISE_ABI_MINOR >= VEYRON_VISE_ABI_MINOR);
static_assert(std::string_view(VEYRON_GAME_BUILD) == std::string_view(vise::natives::kBuild));

namespace {

using veyron::Action;
using veyron::Command;
using veyron::Prompts;
using veyron::ToolResult;

enum class Panel { closed, requested, visible };
enum class Painter : std::uint8_t { none, game, vise_menu };

struct CarView {
    vise::NativeHandle car{};
    veyron::PageId page{};
    std::uint64_t next = 0;
};

struct Session {
    vise::Host host;
    vise_handle_t tick{}, hud{}, key{};
    bool offline = false;
    bool first_tick = true;
    veyron::Menu menu;
    veyron::Gameplay gameplay;
    veyron::Toggles toggles;
    veyron::Movement movement;
    veyron::WeaponEffects weapons;
    veyron::WorldEffects world;
    veyron::MapReveal map;
    veyron::SpeedReader speed;
    veyron::Money money;
    veyron::money::Account shown_account = veyron::money::Account::wallet;
    std::uint64_t balance_at = 0;
    veyron::Spawner spawner;
    veyron::Tuning tuning;
    veyron::Autopilot autopilot;
    veyron::Armory armory;
    veyron::Lights lights;
    veyron::CarTools tools;
    veyron::Garage garage;
    veyron::Valet valet;
    veyron::Closet closet;
    veyron::Atlas atlas;
    veyron::Tailor tailor;
    CarView view;
    veyron::Performer performer;
    veyron::FreeCamera camera;
    veyron::Noclip noclip;
    veyron::Squad squad;
    veyron::FlightControls flight;
    ToolResult camera_news = ToolResult::none;
    bool flying = false;
    veyron::ProfileLibrary profiles;
    std::uint16_t replacement = veyron::catalog::no_vehicle;
    std::uint64_t dirt_at = 0;
    std::uint64_t temper_at = 0;
    std::uint64_t here_at = 0;
    veyron::Navigation navigation;
    veyron::MenuButtons buttons;
    bool warned_controls = false;
    std::uint64_t pad_id = 0;
    bool pad_steering = false;
    bool polling = false;
    bool navigating = false;
    std::uint64_t save_at = 0;
    std::unique_ptr<veyron::update::Updater> updater;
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
std::atomic<bool> steering{false};
std::atomic<Panel> panel{Panel::closed};
std::atomic<std::uint32_t> menu_key{veyron::default_menu_key};
std::atomic<veyron::Menu> display{};
veyron::Overlay overlay;
std::mutex drawing;
std::atomic<Painter> painter{Painter::none};
std::atomic<std::uint64_t> game_frame{0};
std::atomic<Action> keyboard{Action::none};
std::atomic<std::uint64_t> last_frame{0};
std::atomic<std::uint64_t> last_tick{0};
std::atomic<std::uint64_t> loading_until{0};
std::atomic<bool> dismissed{false};
veyron::Speedometer speedometer;
std::atomic<veyron::Dash> dash{};
std::atomic<std::uint64_t> dash_until{0};
veyron::CameraBar camera_bar;
std::atomic<veyron::BarStyle> bar_style{};
std::atomic<std::uint64_t> bar_until{0};
constexpr std::uint64_t frame_timeout_ms = 500;
constexpr std::uint64_t loading_timeout_ms = 5000;
constexpr std::uint64_t bar_time_ms = 5000;
constexpr std::uint64_t bar_fade_ms = 400;

std::uint64_t patience(std::uint64_t now) noexcept
{
    return now < loading_until ? loading_timeout_ms : frame_timeout_ms;
}

bool steers(std::uint32_t key) noexcept
{
    return key == 'W' || key == 'A' || key == 'S' || key == 'D' || key == VK_SPACE;
}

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

    if (steers(key) && !typing)
        steering = true;
    const bool repeat = (modifiers & VISE_KEY_MOD_REPEAT) != 0;
    if (key == menu_key && !repeat) {
        Panel expected = Panel::closed;
        if (!veyron::focused()) {
            panel = Panel::closed;
        } else if (!panel.compare_exchange_strong(expected, Panel::requested)) {
            dismissed = true;
            panel = Panel::closed;
        }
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

Painter calling_painter() noexcept
{
    thread_local const bool from_menu = veyron::thread_started_by(L"vise-menu.asi");
    return from_menu ? Painter::vise_menu : Painter::game;
}

bool game_is_drawing(std::uint64_t now) noexcept
{
    const auto seen = game_frame.load();
    return seen && now <= seen + patience(now);
}

vise_draw_api_v1 without_canvases(const vise_draw_api_v1& source) noexcept
{
    vise_draw_api_v1 draw{};
    const auto size = std::min<std::size_t>(source.size, sizeof(draw));
    std::memcpy(&draw, &source, size);
    draw.size = static_cast<std::uint32_t>(size);
    draw.create_canvas = nullptr;
    draw.update_canvas = nullptr;
    draw.draw_canvas = nullptr;
    draw.destroy_canvas = nullptr;
    return draw;
}

void draw_hud(const vise_draw_api_v1& draw, std::uint64_t now)
{
    const auto state = panel.load();
    const auto tick_time = last_tick.load();
    const auto previous = last_frame.exchange(now);
    if (state == Panel::closed) {
        overlay.hide(draw);
        if (now < dash_until)
            speedometer.draw(draw, dash.load());
        else
            speedometer.hide(draw);
        if (const auto until = bar_until.load(); now < until)
            camera_bar.draw(draw, bar_style.load(),
                            static_cast<float>(std::min(until - now, bar_fade_ms)) / bar_fade_ms);
        else
            camera_bar.hide(draw);
        return;
    }
    speedometer.hide(draw);
    camera_bar.hide(draw);
    if (!veyron::focused() || (previous && now - previous > patience(now)) ||
        (state == Panel::visible && now - tick_time > patience(now))) {
        panel = Panel::closed;
        overlay.hide(draw);
        return;
    }
    if (state == Panel::visible && panel == Panel::visible)
        overlay.draw(draw, display.load(), now);
}

void VISE_CALL on_hud(void*, const vise_draw_api_v1* draw)
{
    const auto caller = calling_painter();
    if (caller == Painter::vise_menu && game_is_drawing(veyron::now_ms()))
        return;
    const std::unique_lock turn(drawing, std::try_to_lock);
    if (!turn)
        return;
    if (!veyron::drawable(draw)) {
        last_frame = 0;
        panel = Panel::closed;
        return;
    }

    const auto now = veyron::now_ms();
    if (caller == Painter::game)
        game_frame = now;
    if (painter.exchange(caller) != caller) {
        overlay.hide(*draw);
        speedometer.hide(*draw);
        camera_bar.hide(*draw);
    }
    if (caller == Painter::game)
        draw_hud(*draw, now);
    else
        draw_hud(without_canvases(*draw), now);
}

void change_money(const Command& command, std::uint64_t now)
{
    auto& menu = session.menu;
    menu.result = session.money.change(session.host, command.account, command.dollars);
    if (menu.result != ToolResult::money_changed)
        return;
    menu.balance = session.money.total();
    session.balance_at = now + 2000;
}

void refresh_balance(std::uint64_t now)
{
    auto& menu = session.menu;
    if (menu.source().kind != veyron::PageKind::money) {
        session.balance_at = 0;
        return;
    }
    if (menu.account == session.shown_account && now < session.balance_at)
        return;
    session.shown_account = menu.account;
    session.balance_at = now + 500;
    menu.balance = session.money.balance(session.host, menu.account);
}

void refresh_vehicle(std::uint64_t now)
{
    auto& menu = session.menu;
    menu.lights = session.lights.shown();
    if (menu.source().kind != veyron::PageKind::customize) {
        session.dirt_at = 0;
        return;
    }
    if (now < session.dirt_at)
        return;
    session.dirt_at = now + 500;
    menu.dirt = veyron::dirt_level(session.host);
}

void refresh_temper(std::uint64_t now)
{
    auto& menu = session.menu;
    if (menu.source().kind != veyron::PageKind::police) {
        session.temper_at = 0;
        return;
    }
    if (now < session.temper_at)
        return;
    session.temper_at = now + 500;
    menu.current_temper = veyron::read_temper(vise::game::NativeInvoker(session.host));
}

bool shows_car(veyron::PageKind page)
{
    using veyron::PageKind;
    return page == PageKind::paint || page == PageKind::mix || page == PageKind::parts ||
           page == PageKind::part_group || page == PageKind::part_slot || page == PageKind::stance;
}

vise::NativeHandle car_in_use()
{
    const vise::game::NativeInvoker game(session.host);
    vise::NativeHandle car;
    const auto ped = vise::game::Player::local(game).ped_handle();
    if (!veyron::available(game, ped) || veyron::current_vehicle(game, ped, car) != ToolResult::none)
        return {};
    return car;
}

void refresh_car(std::uint64_t now)
{
    using veyron::PageKind;
    auto& menu = session.menu;
    auto& tools = session.tools;
    const auto page = menu.source();
    if (!shows_car(page.kind)) {
        session.view = {};
        return;
    }
    const bool painting = page.kind == PageKind::paint || page.kind == PageKind::mix;
    if (painting)
        tools.workshop.prepare_paints(session.host);
    const bool opened = page != session.view.page;
    if (!opened && now < session.view.next)
        return;
    const auto car = car_in_use();
    const bool another = car != session.view.car || !shows_car(session.view.page.kind);
    session.view = {car, page, now + 500};
    if (page.kind == PageKind::stance) {
        menu.stance = tools.stance.of(car);
    } else if (painting) {
        if (another)
            menu.paint.car = tools.workshop.colors(session.host, car);
    } else {
        auto shelf = another || !menu.shelf.in_car ? tools.workshop.shelf(session.host, car) : menu.shelf;
        const bool entered = page.kind == PageKind::part_slot && shelf.open != page.argument;
        if (page.kind == PageKind::part_slot)
            tools.workshop.open_slot(session.host, car, page.argument, shelf);
        if (menu.page() == page)
            menu.set_shelf(shelf, entered);
        else
            menu.shelf = shelf;
    }
}

bool shows_places(veyron::PageKind page)
{
    using veyron::PageKind;
    return page == PageKind::teleport || page == PageKind::places || page == PageKind::place_list ||
           page == PageKind::place_search || page == PageKind::locations || page == PageKind::menu_search;
}

void refresh_here(std::uint64_t now)
{
    auto& menu = session.menu;
    if (!shows_places(menu.page().kind)) {
        session.here_at = 0;
        return;
    }
    if (now < session.here_at)
        return;
    session.here_at = now + 500;
    const vise::game::NativeInvoker game(session.host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    if (!veyron::available(game, ped))
        return;
    if (const auto spot = veyron::read_vec3(game, vise::natives::ENTITY::GET_ENTITY_COORDS, ped, true))
        menu.set_here({spot->x, spot->y});
}

bool in_flight() noexcept
{
    return session.camera.active() || session.noclip.active();
}

ToolResult stop_flying(std::uint64_t now)
{
    return session.camera.active() ? session.camera.stop(session.host) : session.noclip.stop(session.host, now);
}

void update_speedometer(std::uint64_t now)
{
    const auto& preferences = session.menu.preferences;
    std::int32_t menu_open = 0;
    if (!preferences.speedometer.shown || panel != Panel::closed || in_flight() ||
        session.host.is_menu_open(&menu_open) != VISE_OK || menu_open) {
        if (dash_until.exchange(0))
            session.speed.reset();
        return;
    }
    const auto speed = session.speed.read(session.host, now);
    if (speed)
        dash = veyron::Dash{preferences.speedometer, *speed, preferences.scale, preferences.opacity};
    dash_until = speed ? now + frame_timeout_ms : 0;
}

ToolResult save_loadout(int slot)
{
    vise::NativeHandle ped;
    if (const auto result = veyron::check_player(session.host, ped, true); result != ToolResult::none)
        return result;
    const auto carried = veyron::carried_weapons(vise::game::NativeInvoker(session.host), ped);
    if (carried.empty())
        return ToolResult::nothing_carried;
    session.menu.preferences.loadouts[slot] = carried;
    return ToolResult::loadout_saved;
}

ToolResult spawn(std::uint16_t vehicle, std::uint64_t now)
{
    auto& menu = session.menu;
    session.valet.forget();
    stop_flying(now);
    menu.spawned = vehicle;
    return session.spawner.request(session.host, vehicle, menu.preferences.spawn_options, now);
}

ToolResult bring_car(std::uint64_t now)
{
    const auto result = session.gameplay.run(session.host, veyron::Tool::bring_car, 0, now);
    const auto vehicle = session.gameplay.last_vehicle();
    if (result != ToolResult::car_gone || !veyron::catalog::vehicle(vehicle))
        return result;
    session.replacement = vehicle;
    return spawn(vehicle, now);
}

ToolResult set_stance(std::uint64_t now)
{
    vise::NativeHandle ped;
    vise::NativeHandle car;
    auto result = veyron::check_player(session.host, ped);
    if (result == ToolResult::none)
        result = veyron::current_vehicle(vise::game::NativeInvoker(session.host), ped, car);
    if (result == ToolResult::none)
        result = session.tools.stance.set(session.host, car, session.menu.stance, now);
    session.view.next = 0;
    return result;
}

ToolResult set_paint(const Command& command)
{
    const auto layer = static_cast<std::size_t>(command.choice);
    const auto result = session.tools.workshop.paint(session.host, static_cast<veyron::PaintLayer>(layer),
                                                     session.menu.paint.car.colors[layer]);
    if (result != ToolResult::none && result != ToolResult::reading_paints)
        session.view = {};
    return result;
}

ToolResult switch_camera(std::uint64_t now)
{
    if (session.camera.active())
        return session.camera.stop(session.host);
    stop_flying(now);
    session.autopilot.stop(session.host);
    session.flight.reset();
    return session.camera.start(session.host, session.menu.preferences.camera, now);
}

ToolResult switch_noclip(std::uint64_t now)
{
    if (session.noclip.active())
        return session.noclip.stop(session.host, now);
    stop_flying(now);
    session.autopilot.stop(session.host);
    session.performer.stop(session.host);
    session.flight.reset();
    return session.noclip.start(session.host);
}

void prepare_trip(std::uint64_t now)
{
    stop_flying(now);
    session.autopilot.stop(session.host);
    session.performer.stop(session.host);
    loading_until = now + loading_timeout_ms;
}

ToolResult go_to_location(int index, std::uint64_t now)
{
    const auto* spot = session.atlas.spot(index);
    if (!spot)
        return ToolResult::location_failed;
    prepare_trip(now);
    return session.gameplay.go_to(session.host, *spot, now);
}

ToolResult go_to_camera(std::uint64_t now)
{
    if (!session.camera.active())
        return ToolResult::no_camera;
    const auto position = session.camera.position();
    prepare_trip(now);
    return session.gameplay.land_below(session.host, position, now);
}

ToolResult run_tool(const Command& command, std::uint64_t now)
{
    const auto& preferences = session.menu.preferences;
    auto& tools = session.tools;
    switch (command.tool) {
    case veyron::Tool::free_camera:
        return switch_camera(now);
    case veyron::Tool::to_camera:
        return go_to_camera(now);
    case veyron::Tool::noclip:
        return switch_noclip(now);
    case veyron::Tool::fit_part:
        return tools.workshop.fit(session.host, command.slot, command.part);
    case veyron::Tool::full_upgrade:
        return tools.workshop.full_upgrade(session.host);
    case veyron::Tool::back_to_stock:
        return tools.workshop.back_to_stock(session.host);
    case veyron::Tool::original_paint:
        return tools.workshop.original_paint(session.host);
    case veyron::Tool::set_paint:
        return set_paint(command);
    case veyron::Tool::set_stance:
        return set_stance(now);
    case veyron::Tool::give_weapon:
        return session.armory.give(session.host, command.weapon, now);
    case veyron::Tool::get_loadout:
        return session.armory.equip(session.host, veyron::loadout(preferences.loadouts, command.choice), now);
    case veyron::Tool::save_loadout:
        return save_loadout(command.choice);
    case veyron::Tool::drive:
        stop_flying(now);
        if (!session.autopilot.active())
            return session.autopilot.start(session.host, preferences.drive, now);
        session.autopilot.stop(session.host);
        return ToolResult::drive_stopped;
    case veyron::Tool::waypoint:
    case veyron::Tool::location:
    case veyron::Tool::place:
    case veyron::Tool::undo_teleport:
    case veyron::Tool::to_my_car:
        prepare_trip(now);
        break;
    case veyron::Tool::saved_location:
        return go_to_location(command.choice, now);
    case veyron::Tool::reveal_map:
        return session.map.start(session.host, now);
    case veyron::Tool::bring_car:
        stop_flying(now);
        return bring_car(now);
    case veyron::Tool::everything_off:
        stop_flying(now);
        session.menu.freeze_world = false;
        session.autopilot.stop(session.host);
        session.performer.stop(session.host);
        session.squad.dismiss(session.host);
        return ToolResult::everything_off;
    case veyron::Tool::hire_guard:
    case veyron::Tool::bring_guards:
    case veyron::Tool::heal_guards:
    case veyron::Tool::dismiss_guards:
        return veyron::run_squad_tool(session.host, session.squad, preferences.guards, command.tool, now);
    case veyron::Tool::play_animation:
        session.noclip.stop(session.host, now);
        return session.performer.play(session.host, command.animation, now);
    case veyron::Tool::stop_animation:
        return session.performer.stop(session.host);
    case veyron::Tool::switch_light:
        return session.lights.flip(session.host, static_cast<veyron::Light>(command.choice), now);
    case veyron::Tool::random_plate:
        tools.fitter = {};
        break;
    case veyron::Tool::set_plate:
        tools.fitter = {};
        return veyron::set_plate(session.host, tools.plates, preferences.plate);
    case veyron::Tool::set_dirt:
        session.dirt_at = now + 500;
        break;
    case veyron::Tool::set_temper:
        session.temper_at = 0;
        break;
    default:
        break;
    }
    return session.gameplay.run(session.host, command.tool, command.choice, now);
}

void run_garage(const Command& command, std::uint64_t now)
{
    auto& menu = session.menu;
    const auto* saved = session.garage.car(command.choice);
    if (command.garage == veyron::GarageAction::spawn) {
        menu.result = saved ? spawn(saved->vehicle, now) : ToolResult::car_failed;
        if (menu.result == ToolResult::spawning)
            session.valet.expect(*saved);
    } else if (command.garage == veyron::GarageAction::put_on) {
        menu.result = saved ? session.valet.put_on(session.host, session.tools, *saved) : ToolResult::car_failed;
    } else {
        veyron::run_garage_command(session.host, session.garage, session.tools, menu, command);
    }
}

bool navigate(bool opening)
{
    session.polling = true;
    session.navigating = true;
    const auto pad = veyron::read_gamepad();
    session.pad_steering = pad.steering;
    auto& menu = session.menu;
    if (opening) {
        session.navigation = {};
        dismissed = false;
        menu.opened();
        const auto news = std::exchange(session.camera_news, ToolResult::none);
        if (session.camera.active() || news != ToolResult::none)
            menu.open_camera(news);
        else if (session.noclip.active())
            menu.open_noclip();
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

    menu.plate_problem = veyron::plate_problem(session.host, session.tools.plates);
    menu.parts_problem = session.tools.workshop.problem(session.host);
    menu.stance_problem = session.tools.stance.problem(session.host);
    typed.drain([&](char letter) { menu.type(letter); });
    const auto previous = menu.preferences;
    const auto action = key != Action::none ? key : controller;
    const auto now = veyron::now_ms();
    const bool pending = session.gameplay.pending();
    if (action == Action::back)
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
        if (!pending || command.tool == veyron::Tool::everything_off)
            menu.result = run_tool(command, now);
        keep_open = (command.tool != veyron::Tool::free_camera && command.tool != veyron::Tool::noclip) || !in_flight();
        break;
    case Command::Kind::spawn:
        session.replacement = veyron::catalog::no_vehicle;
        menu.result = spawn(command.vehicle, now);
        break;
    case Command::Kind::profile:
        veyron::run_profile_command(session.host, session.profiles, menu, command);
        break;
    case Command::Kind::garage:
        run_garage(command, now);
        break;
    case Command::Kind::outfit:
        veyron::run_outfit_command(session.host, session.closet, session.tailor, menu, command, now);
        break;
    case Command::Kind::location:
        veyron::run_location_command(session.host, session.atlas, menu, command);
        break;
    case Command::Kind::money:
        if (!pending)
            change_money(command, now);
        break;
    case Command::Kind::update:
        if (session.updater)
            session.updater->install();
        break;
    case Command::Kind::cancel_update:
        if (session.updater)
            session.updater->cancel();
        break;
    case Command::Kind::copy_link:
        if (session.updater)
            menu.result = veyron::copy_text(session.updater->link()) ? ToolResult::link_copied
                                                                     : ToolResult::clipboard_busy;
        break;
    }
    if (menu.result == ToolResult::spawning)
        menu.progress = static_cast<std::uint8_t>(session.spawner.progress());
    else if (menu.result == ToolResult::fetching)
        menu.progress = static_cast<std::uint8_t>(session.armory.progress());
    else if (menu.result == ToolResult::downloading)
        menu.progress = menu.update.progress;
    else if (menu.result == ToolResult::fitting || menu.result == ToolResult::reading_paints)
        menu.progress = static_cast<std::uint8_t>(session.tools.workshop.progress());
    else if (menu.result == ToolResult::changing)
        menu.progress = static_cast<std::uint8_t>(session.tailor.progress());
    else if (menu.result == ToolResult::hiring)
        menu.progress = static_cast<std::uint8_t>(session.squad.progress());
    else
        menu.progress = static_cast<std::uint8_t>(session.gameplay.progress());
    refresh_balance(now);
    refresh_vehicle(now);
    refresh_car(now);
    refresh_temper(now);
    refresh_here(now);
    menu.filming = session.camera.active();
    menu.flying = session.noclip.active();
    menu.guards = static_cast<std::uint8_t>(session.squad.size());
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
    const auto now = veyron::now_ms();
    if (!frame || (now > frame && now - frame > patience(now)) || !veyron::focused() ||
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
        dismissed = true;
        panel = Panel::closed;
        return;
    }
    last_tick = veyron::now_ms();
    Panel pending = Panel::requested;
    if (panel.compare_exchange_strong(pending, Panel::visible))
        session.host.log(VISE_LOG_INFO, painter == Painter::vise_menu ? "Veyron: menu opened on VISE Menu's overlay"
                                                                      : "Veyron: menu opened");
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

void update_armory(std::uint64_t now)
{
    if (!session.armory.busy())
        return;
    auto& menu = session.menu;
    const auto result = session.armory.update(session.host, now);
    if (result != ToolResult::none) {
        menu.result = result;
        menu.weapon = session.armory.weapon();
        menu.arrived = static_cast<std::uint8_t>(session.armory.arrived());
        menu.expected = static_cast<std::uint8_t>(session.armory.expected());
        menu.progress = 0;
        display = menu;
    } else if (menu.result == ToolResult::fetching) {
        menu.progress = static_cast<std::uint8_t>(session.armory.progress());
        display = menu;
    }
}

void update_outfit(std::uint64_t now)
{
    if (!session.tailor.busy())
        return;
    auto& menu = session.menu;
    const auto result = session.tailor.update(session.host, now);
    if (result != ToolResult::none) {
        menu.result = result;
        menu.arrived = static_cast<std::uint8_t>(session.tailor.worn());
        menu.expected = static_cast<std::uint8_t>(session.tailor.expected());
        menu.progress = 0;
        display = menu;
    } else if (menu.result == ToolResult::changing) {
        menu.progress = static_cast<std::uint8_t>(session.tailor.progress());
        display = menu;
    }
}

void update_cars(std::uint64_t now)
{
    auto& menu = session.menu;
    auto& workshop = session.tools.workshop;
    const auto result = workshop.update(session.host, now);
    if (result != ToolResult::none) {
        menu.result = result;
        menu.arrived = static_cast<std::uint8_t>(workshop.taken());
        menu.expected = static_cast<std::uint8_t>(workshop.wanted());
        session.view = {};
        if (result == ToolResult::car_ready)
            session.valet.finish(session.host, session.tools, now);
        display = menu;
    } else if (menu.result == ToolResult::reading_paints && !workshop.reading_paints()) {
        menu.result = ToolResult::none;
        display = menu;
    }
    session.tools.stance.update(session.host, now);
    if (const auto fitted = session.tools.fitter.update(session.host, session.tools.plates, now);
        fitted != ToolResult::none) {
        menu.result = fitted;
        display = menu;
    }
}

void update_map(std::uint64_t now)
{
    if (!session.map.running())
        return;
    auto& menu = session.menu;
    const auto result = session.map.update(session.host, now);
    if (result != ToolResult::revealing_map)
        menu.result = result;
    else if (menu.result != ToolResult::revealing_map)
        return;
    menu.progress = static_cast<std::uint8_t>(session.map.progress());
    display = menu;
}

void update_trip(std::uint64_t now)
{
    if (!session.gameplay.traveling())
        return;
    loading_until = now + loading_timeout_ms;
    if (panel == Panel::closed && !session.navigating)
        session.menu.result = session.gameplay.update(session.host, now);
}

bool watching_controls()
{
    return session.autopilot.active() || session.performer.active() || in_flight();
}

bool player_steered()
{
    const bool pressed = steering.exchange(false);
    if (!watching_controls() || in_flight())
        return false;
    if (panel == Panel::closed) {
        session.polling = true;
        session.pad_steering = veyron::read_gamepad().steering;
    }
    return pressed || session.pad_steering;
}

void update_autopilot(bool steered, std::uint64_t now)
{
    auto& menu = session.menu;
    if (session.autopilot.active()) {
        const auto result = session.autopilot.update(session.host, menu.preferences.drive, steered, now);
        if (result != ToolResult::none) {
            menu.result = result;
            display = menu;
        }
    }
    if (menu.driving != session.autopilot.active()) {
        menu.driving = session.autopilot.active();
        display = menu;
    }
}

veyron::Steering fly(std::uint64_t now)
{
    auto& menu = session.menu;
    if (!std::exchange(session.flying, true)) {
        bar_style = veyron::BarStyle{menu.prompts, menu.preferences.scale, menu.preferences.opacity,
                                    session.camera.active(), menu.preferences.menu_key};
        bar_until = now + bar_time_ms;
    }
    session.buttons.capture(veyron::Capture::flying);
    veyron::suppress_menu_actions(session.host, true);
    session.polling = true;
    return session.flight.read(veyron::read_gamepad(), veyron::key_held);
}

void rest_flight()
{
    session.flying = false;
    session.flight.reset();
    bar_until = 0;
}

ToolResult move_flight(const veyron::Steering& wish, float seconds, std::uint64_t now)
{
    const auto& preferences = session.menu.preferences;
    if (wish.stop)
        return stop_flying(now);
    if (session.camera.active())
        return session.camera.update(session.host, preferences.camera, wish, seconds, now);
    return session.noclip.update(session.host, preferences.noclip_speed, wish, seconds, now);
}

void update_flight(double seconds, std::uint64_t now)
{
    session.noclip.land(session.host, now);
    if (!in_flight()) {
        rest_flight();
        return;
    }
    std::int32_t game_menu = 0;
    const bool playing = veyron::focused() && session.host.is_menu_open(&game_menu) == VISE_OK && !game_menu;
    veyron::Steering wish;
    if (playing && panel == Panel::closed)
        wish = fly(now);
    else
        rest_flight();
    if (playing)
        veyron::suppress_player_actions(session.host);

    auto& menu = session.menu;
    const auto result = move_flight(wish, static_cast<float>(seconds), now);
    if (in_flight())
        return;
    rest_flight();
    menu.filming = menu.flying = false;
    if (panel != Panel::closed) {
        menu.result = result;
    } else if (result == ToolResult::camera_refused && playing) {
        session.camera_news = result;
        panel = Panel::requested;
    }
    display = menu;
}

veyron::WorldOptions world_options()
{
    auto options = session.menu.preferences.world;
    if (session.camera.active() && session.menu.freeze_world)
        options.speed = veyron::frozen_world_speed;
    return options;
}

void VISE_CALL on_tick(void*, double seconds)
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
    if (panel == Panel::closed && session.navigating) {
        const bool on_purpose = dismissed.exchange(false);
        if (on_purpose || !session.gameplay.traveling())
            session.gameplay.cancel(session.host);
        else
            session.host.log(VISE_LOG_INFO, "Veyron: menu closed by itself, the teleport goes on");
        session.navigating = false;
        typing = false;
        typed.clear();
    }
    if (panel == Panel::closed && session.polling && !watching_controls()) {
        veyron::release_gamepad();
        session.polling = false;
    }
    if (const auto spawn = session.spawner.update(session.host, veyron::now_ms()); spawn != ToolResult::none) {
        auto& menu = session.menu;
        if (spawn == ToolResult::spawned) {
            menu.preferences.recent.push_front(session.spawner.vehicle());
            session.save_at = veyron::now_ms() + 350;
            if (menu.preferences.has(veyron::SpawnOption::custom_plate) && !session.valet.expecting())
                session.tools.fitter.begin(session.spawner.last(), menu.preferences.plate, veyron::now_ms());
        }
        menu.spawned = session.spawner.vehicle();
        const bool replaced = spawn == ToolResult::spawned && menu.spawned == session.replacement;
        menu.result = replaced ? ToolResult::car_replaced : spawn;
        if (spawn == ToolResult::spawned && session.valet.expecting(menu.spawned))
            menu.result = session.valet.deliver(session.host, session.tools, session.spawner.last());
        session.valet.forget();
        session.replacement = veyron::catalog::no_vehicle;
        menu.progress = 0;
        display = menu;
    } else if (session.menu.result == ToolResult::spawning) {
        session.menu.progress = static_cast<std::uint8_t>(session.spawner.progress());
        display = session.menu;
    }
    const auto& preferences = session.menu.preferences;
    const auto now = veyron::now_ms();
    update_trip(now);
    update_flight(seconds, now);
    update_cars(now);
    update_outfit(now);
    if (veyron::update_squad(session.host, session.squad, session.menu, !in_flight() && !session.gameplay.traveling(), now))
        display = session.menu;
    session.gameplay.watch(session.host, now);
    update_armory(now);
    const bool steered = player_steered();
    update_autopilot(steered, now);
    session.performer.update(session.host, steered, now);
    session.lights.update(session.host, now);
    session.tuning.update(session.host, preferences.tuning, preferences.toggles, now);
    session.world.update(session.host, world_options(), preferences.toggles, now);
    update_map(now);
    session.weapons.update(session.host, preferences.weapons, now);
    session.movement.update(session.host, preferences.run_speed, preferences.toggles, now, session.world.time_scale());
    const bool guarded = session.camera.active() || session.noclip.safe();
    const auto safe = guarded ? bit(veyron::Toggle::god_mode) : veyron::ToggleSet{0};
    session.toggles.update(session.host, preferences.toggles | session.movement.safeguards() | safe, now);
    update_speedometer(now);
    if (auto* updater = session.updater.get()) {
        if (session.menu.preferences.updates)
            updater->start();
        if (const auto& status = updater->poll(); status.serial != session.menu.update.serial) {
            session.menu.set_update(status);
            display = session.menu;
        }
        veyron::update::Log entry;
        while (updater->take_log(entry))
            session.host.log(entry.warning ? VISE_LOG_WARN : VISE_LOG_INFO, entry.text);
    }
    if (veyron::preview::Report report; overlay.photo_report(report))
        session.host.log(report.problem ? VISE_LOG_WARN : VISE_LOG_INFO, report.text);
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
    speedometer = {};
    dash_until = 0;
    camera_bar = {};
    bar_until = 0;
    last_frame = 0;
    game_frame = 0;
    painter = Painter::none;
    last_tick = 0;
    loading_until = 0;
    dismissed = false;
    session = {};
}

void start_updater(const vise::Host& host)
{
    try {
        session.updater = std::make_unique<veyron::update::Updater>(
            veyron::update::Host{VEYRON_VERSION, VEYRON_GAME_BUILD});
    } catch (...) {
        host.log(VISE_LOG_WARN, "Veyron: update checks are off for this session");
    }
}

void load_settings(const vise::Host& host)
{
    veyron::SettingsReport report;
    auto& preferences = session.menu.preferences;
    preferences = veyron::load_preferences(&report);
    menu_key = preferences.menu_key;
    session.buttons.opener = preferences.menu_key;
    if (report.unknown_menu_key)
        host.log(VISE_LOG_WARN, "Veyron: menu_key is not a key Veyron can use, using F3");
    if (report.missing)
        session.save_at = veyron::now_ms();
}

void log_ready(const vise::Host& host)
{
    const auto key = veyron::menu_key_name(session.menu.preferences.menu_key);
    char message[128];
    std::snprintf(message, sizeof(message), "Veyron: ready, v" VEYRON_VERSION ", ABI " VEYRON_VISE_ABI
                  ", GTA VI " VEYRON_GAME_BUILD ", closed (%.*s)", static_cast<int>(key.size()), key.data());
    host.log(VISE_LOG_INFO, message);
}

vise_status_t check_host(const vise_host_api_v1* api) noexcept
{
    if (!api)
        return VISE_ERR_INVALID_ARG;
    const bool supported = api->size >= sizeof(*api) && api->abi_major == VEYRON_VISE_ABI_MAJOR &&
                           api->abi_minor >= VEYRON_VISE_ABI_MINOR;
    return supported ? VISE_OK : VISE_ERR_ABI_MISMATCH;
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
        if (host.target_image(&target) != VISE_OK || vise::view(target.build) != VEYRON_GAME_BUILD) {
            host.log(VISE_LOG_ERROR, "Veyron: expected GTA VI build " VEYRON_GAME_BUILD);
            return VISE_ERR_NOT_SUPPORTED;
        }
    }

    if (auto result = host.register_tick(on_tick, nullptr, &session.tick); result != VISE_OK)
        return result;
    if (!session.offline) {
        session.buttons = veyron::menu_buttons();
        load_settings(host);
        std::filesystem::path banner;
        std::filesystem::path folder;
        try {
            folder = veyron::settings_path().parent_path();
            if (!folder.empty()) {
                banner = folder / L"Veyron" / L"banner.png";
                session.profiles = veyron::ProfileLibrary(folder / L"Veyron" / L"profiles");
                session.garage = veyron::Garage(folder / L"Veyron" / L"garage");
                session.closet = veyron::Closet(folder / L"Veyron" / L"outfits");
                session.atlas = veyron::Atlas(folder / L"Veyron" / L"locations");
            }
        } catch (...) {
            host.log(VISE_LOG_WARN, "Veyron: could not locate banner.png");
        }
        try {
            overlay = veyron::Overlay(banner, veyron::preview::game_store(folder));
        } catch (...) {
            overlay = veyron::Overlay(banner);
            host.log(VISE_LOG_WARN, "Veyron: vehicle photos are off for this session");
        }
        if (auto result = host.register_hud(on_hud, nullptr, &session.hud); result != VISE_OK)
            return result;
        if (auto result = host.register_key(on_key, nullptr, &session.key); result != VISE_OK)
            return result;
        start_updater(host);
    }
    return VISE_OK;
}

}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* api, vise_plugin_info_v1* info)
{
    const vise::Host host(api);
    if (const auto status = check_host(api); status != VISE_OK) {
        if (api && api->size >= sizeof(*api) && api->abi_major == VISE_ABI_MAJOR)
            host.log(VISE_LOG_ERROR, "Veyron: incompatible host, requires VISE ABI " VEYRON_VISE_ABI);
        return status;
    }
    if (session.host)
        return VISE_ERR_ALREADY_REGISTERED;
    if (const auto status = vise::fill_info(info, "Veyron", VEYRON_VERSION, "Daimy"); status != VISE_OK)
        return status;
    info->abi_minor = VEYRON_VISE_ABI_MINOR;

    session.host = host;
    if (const auto status = start(host); status != VISE_OK) {
        char message[128];
        std::snprintf(message, sizeof(message), "Veyron: startup failed (%s)", vise_status_name(status));
        host.log(VISE_LOG_ERROR, message);
        stop();
        return status;
    }
    if (session.offline)
        host.log(VISE_LOG_INFO, "Veyron: offline host, ABI " VEYRON_VISE_ABI ", tick only");
    else
        log_ready(host);
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* api)
{
    if (!api || session.host.get() != api)
        return;
    stop();
    vise::Host(api).log(VISE_LOG_INFO, "Veyron: shutdown");
}
