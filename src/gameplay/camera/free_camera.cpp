#include "free_camera.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using vise::Vec3;
using namespace vise::natives;

static constexpr std::int32_t rotation_order = 2;
static constexpr std::uint64_t second_try = 250;
static constexpr std::uint64_t give_up = 500;
static constexpr float apart_from_game_camera = 0.25f;
static constexpr std::array camera_types{vise::game::joaat32("DEFAULT_SCRIPTED_CAMERA"),
                                         vise::game::Camera::kCamDefaultAnimated};

static std::optional<NativeHandle> body_of(NativeInvoker game, NativeHandle ped) noexcept
{
    const auto car = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!car)
        return std::nullopt;
    return car->valid() && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, *car) ? *car : ped;
}

static float mouse_axis(NativeInvoker game, std::uint32_t input) noexcept
{
    constexpr float sensitivity = 1.4f;
    constexpr float fastest = 4.f;
    float moved = read_float(game, PAD::GET_CONTROL_UNBOUND_NORMAL, std::int32_t{0}, input).value_or(0.f);
    if (moved == 0)
        moved = read_float(game, PAD::GET_CONTROL_NORMAL, std::int32_t{0}, input).value_or(0.f);
    return std::clamp(moved * sensitivity, -fastest, fastest);
}

static Steering with_mouse(NativeInvoker game, Steering steering) noexcept
{
    if (steering.mouse) {
        steering.turn = mouse_axis(game, vise::game::joaat32("INPUT_LOOK_LR"));
        steering.look_up = -mouse_axis(game, vise::game::joaat32("INPUT_LOOK_UD"));
    }
    return steering;
}

ToolResult FreeCamera::start(vise::Host host, const CameraOptions& chosen, std::uint64_t now) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    if (read_int(game, STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS) != 0)
        return ToolResult::unavailable;
    const auto position = read_vec3(game, CAMERA::GET_GAMEPLAY_CAM_COORD);
    const auto rotation = read_vec3(game, CAMERA::GET_GAMEPLAY_CAM_ROT, rotation_order);
    const auto body = body_of(game, ped);
    if (!position || !rotation || !body)
        return ToolResult::unavailable;

    const vise::game::Entity entity(game, *body);
    momentum = *body == ped ? Vec3{} : entity.get_velocity();
    if (!entity.freeze_entity_position(true))
        return ToolResult::unavailable;
    pilot = ped;
    held = *body;
    options = chosen;
    started = now;
    showing = false;
    type = 0;
    flight.begin({{position->x, position->y, position->z + apart_from_game_camera}, *rotation,
                  static_cast<float>(chosen.fov)});
    create(game);
    return ToolResult::none;
}

void FreeCamera::create(NativeInvoker game) noexcept
{
    const auto& view = flight.view();
    camera = read_int(game, CAMERA::CREATE_CAMERA_WITH_PARAMS, camera_types[type], view.position, view.rotation,
                      view.fov, true, rotation_order).value_or(-1);
    if (!exists(game))
        return;
    game.invoke_void(CAMERA::SET_CAM_ACTIVE, camera, true);
    vise::game::Camera(game).render_script_cams(true);
}

void FreeCamera::destroy(NativeInvoker game) noexcept
{
    vise::game::Camera(game).render_script_cams(false);
    if (exists(game)) {
        game.invoke_void(CAMERA::SET_CAM_ACTIVE, camera, false);
        game.invoke_void(CAMERA::DESTROY_CAM, camera, false);
    }
    camera = -1;
}

bool FreeCamera::exists(NativeInvoker game) const noexcept
{
    return camera >= 0 && game.call<bool>(CAMERA::DOES_CAM_EXIST, camera);
}

bool FreeCamera::on_screen(NativeInvoker game) const noexcept
{
    if (game.call<bool>(CAMERA::IS_CAM_RENDERING, camera))
        return true;
    const auto seen = read_vec3(game, CAMERA::GET_FINAL_RENDERED_CAM_COORD);
    const auto& [x, y, z] = position();
    return seen && std::hypot(seen->x - x, seen->y - y, seen->z - z) < apart_from_game_camera / 5;
}

ToolResult FreeCamera::interruption(vise::Host host) const noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    if (ped != pilot || body_of(game, ped) != held || read_int(game, STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS) != 0 ||
        (showing && !exists(game)))
        return ToolResult::camera_stopped;
    return ToolResult::none;
}

ToolResult FreeCamera::wait_for_picture(vise::Host host, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    if (exists(game) && on_screen(game)) {
        showing = true;
        return ToolResult::none;
    }
    if (now - started >= give_up) {
        host.log(VISE_LOG_WARN, "Veyron: the free camera did not start, everything was put back");
        stop(host);
        return ToolResult::camera_refused;
    }
    if (now - started >= second_try && type + 1 < camera_types.size()) {
        destroy(game);
        ++type;
        create(game);
    }
    return ToolResult::none;
}

ToolResult FreeCamera::update(vise::Host host, const CameraOptions& chosen, const Steering& steering, float seconds,
                              std::uint64_t now) noexcept
{
    if (!active())
        return ToolResult::none;
    if (const auto result = interruption(host); result != ToolResult::none) {
        stop(host);
        return result;
    }
    if (!showing) {
        if (const auto result = wait_for_picture(host, now); !showing)
            return result;
    }
    if (chosen.fov != options.fov)
        flight.set_fov(chosen.fov);
    options = chosen;
    const NativeInvoker game(host);
    flight.move(with_mouse(game, steering), options.speed, seconds);
    apply(game);
    return ToolResult::none;
}

void FreeCamera::apply(NativeInvoker game) const noexcept
{
    const auto& view = flight.view();
    game.invoke_void(CAMERA::SET_CAM_COORD, camera, view.position, false);
    game.invoke_void(CAMERA::SET_CAM_ROT, camera, view.rotation, rotation_order, false);
    game.invoke_void(CAMERA::SET_CAM_FOV, camera, view.fov);
    vise::game::Streaming(game).set_focus_pos_and_vel(view.position);
}

ToolResult FreeCamera::stop(vise::Host host) noexcept
{
    if (!active())
        return ToolResult::no_camera;
    const NativeInvoker game(host);
    destroy(game);
    vise::game::Streaming(game).clear_focus();
    if (game.call<bool>(ENTITY::DOES_ENTITY_EXIST, held)) {
        const vise::game::Entity entity(game, held);
        entity.freeze_entity_position(false);
        if (held != pilot && std::hypot(momentum.x, momentum.y, momentum.z) > 0.5f)
            entity.set_velocity(momentum);
    }
    pilot = held = {};
    showing = false;
    return ToolResult::camera_stopped;
}

}
