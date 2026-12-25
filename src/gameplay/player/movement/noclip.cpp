#include "noclip.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/current.hpp"

#include <cmath>
#include <optional>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using vise::Vec3;
using namespace vise::natives;

static constexpr std::int32_t rotation_order = 2;
static constexpr float moved_by_the_game = 3.f;
static constexpr float knee_deep = 0.15f;
static constexpr float head_height = 1.95f;
static constexpr std::uint64_t longest_fall = 8000;
static constexpr std::uint64_t after_landing = 1000;

static std::optional<Vec3> position_of(NativeInvoker game, NativeHandle entity) noexcept
{
    return read_vec3(game, ENTITY::GET_ENTITY_COORDS, entity, true);
}

ToolResult Noclip::start(vise::Host host) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    const auto body = body_of(game, ped);
    if (!body || read_int(game, STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS) != 0)
        return ToolResult::unavailable;
    const auto position = position_of(game, *body);
    const auto facing = read_float(game, ENTITY::GET_ENTITY_HEADING, *body);
    const vise::game::Entity entity(game, *body);
    if (!position || !facing || !entity.freeze_entity_position(true))
        return ToolResult::unavailable;
    unprotect(game);
    entity.set_entity_collision(false, false);
    if (*body != ped)
        entity.set_invincible(true);
    pilot = ped;
    held = *body;
    heading = *facing;
    flight.begin({.position = *position});
    return ToolResult::none;
}

ToolResult Noclip::interruption(vise::Host host) const noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    return ped == pilot && body_of(game, ped) == held && read_int(game, STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS) == 0
               ? ToolResult::none : ToolResult::noclip_stopped;
}

ToolResult Noclip::update(vise::Host host, CameraSpeed speed, const Steering& steering, float seconds,
                          std::uint64_t now) noexcept
{
    if (!active())
        return ToolResult::none;
    if (const auto result = interruption(host); result != ToolResult::none) {
        stop(host, now);
        return result;
    }
    const NativeInvoker game(host);
    const auto position = position_of(game, held);
    const auto look = read_vec3(game, CAMERA::GET_GAMEPLAY_CAM_ROT, rotation_order);
    if (!position || !look)
        return ToolResult::none;
    const auto& wanted = flight.view().position;
    if (std::hypot(position->x - wanted.x, position->y - wanted.y, position->z - wanted.z) > moved_by_the_game)
        flight.place(*position);
    flight.face(*look);
    flight.move({.forward = steering.forward, .right = steering.right, .up = steering.up, .fast = steering.fast}, speed,
                seconds);
    if (steering.forward != 0 || steering.right != 0)
        heading = look->z;
    vise::game::Entity(game, held).teleport(flight.view().position, heading);
    return ToolResult::none;
}

void Noclip::leave_floor(NativeInvoker game) const noexcept
{
    constexpr float probe_height = 2.2f;
    const auto position = position_of(game, held);
    if (!position)
        return;
    const auto [x, y, z] = *position;
    const auto ground = vise::game::World(game).get_ground_z({x, y, z + probe_height});
    if (ground && *ground >= z - knee_deep && *ground <= z + head_height)
        vise::game::Entity(game, held).teleport({x, y, *ground + (held == pilot ? 1.05f : 1.35f)}, heading);
}

ToolResult Noclip::stop(vise::Host host, std::uint64_t now) noexcept
{
    if (!active())
        return ToolResult::none;
    const NativeInvoker game(host);
    if (game.call<bool>(ENTITY::DOES_ENTITY_EXIST, held)) {
        leave_floor(game);
        const vise::game::Entity entity(game, held);
        entity.set_entity_collision(true, true);
        entity.freeze_entity_position(false);
        entity.set_velocity({0, 0, -0.1f});
        falling = held;
        released = airborne_at = now;
    }
    held = {};
    return ToolResult::noclip_stopped;
}

void Noclip::unprotect(NativeInvoker game) noexcept
{
    if (falling.valid() && falling != pilot && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, falling))
        vise::game::Entity(game, falling).set_invincible(false);
    falling = {};
}

void Noclip::land(vise::Host host, std::uint64_t now) noexcept
{
    if (active() || !falling.valid())
        return;
    const NativeInvoker game(host);
    if (read_int(game, ENTITY::IS_ENTITY_IN_AIR, falling).value_or(0) != 0)
        airborne_at = now;
    if (now - airborne_at >= after_landing || now - released >= longest_fall)
        unprotect(game);
}

}
