#include "teleport.hpp"
#include "landmarks.hpp"
#include "gameplay/natives.hpp"
#include "places/catalog/places.hpp"

#include <algorithm>
#include <cstdio>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using vise::Vec3;
using namespace vise::natives;

static constexpr float probe_height = 1000.f;
static constexpr float focus_height = 50.f;
static constexpr float headroom = 1.5f;
static constexpr float deepest_step = 8.f;
static constexpr float steps_up[] = {5.f, 15.f, 40.f, 150.f};
static constexpr std::uint64_t scene_wait = 2500;
static constexpr std::uint64_t floor_wait = 750;
static constexpr std::uint64_t ground_timeout = 8000;
static constexpr std::uint64_t settle_timeout = 1500;

static void report(vise::Host host, const char* outcome, Vec3 position, std::uint64_t elapsed) noexcept
{
    char text[112];
    std::snprintf(text, sizeof(text), "Veyron: %s %.1f, %.1f, %.1f after %llu ms", outcome, position.x, position.y,
                  position.z, elapsed);
    host.log(VISE_LOG_INFO, text);
}

ToolResult Teleport::to_waypoint(vise::Host host, NativeHandle ped, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const auto active = read_int(game, MAP::IS_WAYPOINT_ACTIVE);
    if (!active)
        return ToolResult::unavailable;
    if (!*active)
        return ToolResult::no_waypoint;
    const auto waypoint = read_vec3(game, MAP::_GET_WAYPOINT_COORDS);
    if (!waypoint)
        return ToolResult::unavailable;
    return start(host, ped, {.position = {waypoint->x, waypoint->y, probe_height}}, now);
}

ToolResult Teleport::to_landmark(vise::Host host, NativeHandle ped, int index, std::uint64_t now) noexcept
{
    if (index < 0 || index >= static_cast<int>(landmarks.size()))
        return ToolResult::unavailable;
    const auto& place = landmarks[index];
    return start(host, ped, {.position = {place.x, place.y, probe_height}, .known_z = place.fallback_z}, now);
}

ToolResult Teleport::to_place(vise::Host host, NativeHandle ped, int index, std::uint64_t now) noexcept
{
    const auto* place = index < 0 ? nullptr : places::place(static_cast<std::uint16_t>(index));
    if (!place)
        return ToolResult::unavailable;
    if (place->z == 0)
        return start(host, ped, {.position = {place->x, place->y, probe_height}}, now);
    return start(host, ped, {.position = {place->x, place->y, place->z + headroom}, .known_z = place->z + 1.f,
                             .deepest = place->z - deepest_step, .search_up = true}, now);
}

ToolResult Teleport::to_ground_below(vise::Host host, NativeHandle ped, Vec3 position, std::uint64_t now) noexcept
{
    return start(host, ped, {.position = position}, now);
}

ToolResult Teleport::to_spot(vise::Host host, NativeHandle ped, Vec3 position, float heading,
                             std::uint64_t now) noexcept
{
    return start(host, ped, {.position = position, .heading = heading, .find_ground = false}, now);
}

ToolResult Teleport::undo(vise::Host host, NativeHandle ped, std::uint64_t now) noexcept
{
    if (!back)
        return ToolResult::no_undo;
    return to_spot(host, ped, back->position, back->heading, now);
}

ToolResult Teleport::start(vise::Host host, NativeHandle ped, const Goal& destination, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    if (read_int(game, STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS) != 0)
        return ToolResult::unavailable;
    const auto car = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!car)
        return ToolResult::unavailable;
    const auto entity = car->valid() && available(game, *car) ? *car : ped;
    const auto position = read_vec3(game, ENTITY::GET_ENTITY_COORDS, entity, true);
    const auto current_heading = read_float(game, ENTITY::GET_ENTITY_HEADING, entity);
    if (!position || !current_heading || !vise::game::Entity(game, entity).freeze_entity_position(true))
        return ToolResult::unavailable;

    target = entity;
    in_vehicle = entity != ped;
    origin = {*position, *current_heading};
    goal = destination;
    facing = destination.heading.value_or(*current_heading);
    placed = false;
    loaded_after.reset();
    started = now;
    percent = 0;

    const vise::game::Streaming streaming(game);
    const Vec3 focus{goal.position.x, goal.position.y,
                     goal.find_ground ? goal.known_z.value_or(focus_height) : goal.position.z};
    streaming.set_focus_pos_and_vel(focus);
    streaming.request_collision_at_coord(focus);
    if (!streaming.load_scene_start_sphere(focus, 80.f))
        host.log(VISE_LOG_WARN, "Veyron: teleport scene load did not start, waiting on collision");
    return ToolResult::checking;
}

std::optional<float> Teleport::floor(NativeInvoker game, bool settled) const noexcept
{
    const auto search_from = [&](float height) -> std::optional<float> {
        const auto found = vise::game::World(game).get_ground_z({goal.position.x, goal.position.y, height});
        return found && *found >= goal.deepest ? found : std::nullopt;
    };
    const auto nearest = search_from(goal.position.z);
    if (nearest || !goal.search_up || !settled)
        return nearest;
    for (const float step : steps_up) {
        if (const auto higher = search_from(goal.position.z + step))
            return higher;
    }
    return search_from(probe_height);
}

std::optional<float> Teleport::landing(NativeInvoker game, std::uint64_t elapsed) noexcept
{
    const vise::game::Streaming streaming(game);
    const bool loaded = elapsed >= scene_wait || streaming.is_load_scene_loaded();
    if (loaded && !loaded_after)
        loaded_after = elapsed;
    const auto& [x, y, z] = goal.position;
    if (!goal.find_ground)
        return loaded ? std::optional{z} : std::nullopt;

    streaming.request_collision_at_coord({x, y, goal.known_z.value_or(focus_height)});
    const auto ground = floor(game, loaded_after && elapsed - *loaded_after >= floor_wait);
    if (!ground)
        return elapsed >= ground_timeout ? goal.known_z : std::nullopt;
    if (!loaded)
        return std::nullopt;
    const auto water = vise::game::Water(game).get_water_height_no_waves({x, y, *ground});
    return std::max(*ground, water.value_or(*ground)) + (in_vehicle ? 1.f : 0.6f);
}

ToolResult Teleport::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!pending())
        return ToolResult::none;
    const NativeInvoker game(host);
    if (!game.call<bool>(ENTITY::DOES_ENTITY_EXIST, target)) {
        finish(host);
        return ToolResult::no_player;
    }

    const auto elapsed = now - started;
    if (!placed) {
        const auto z = landing(game, elapsed);
        if (!z) {
            if (elapsed < ground_timeout) {
                percent = static_cast<unsigned>(std::min<std::uint64_t>(90, elapsed * 90 / ground_timeout));
                return ToolResult::checking;
            }
            report(host, "no ground found for the teleport to", goal.position, elapsed);
            finish(host);
            return ToolResult::no_ground;
        }
        if (!vise::game::Entity(game, target).teleport({goal.position.x, goal.position.y, *z}, facing)) {
            finish(host);
            return ToolResult::unavailable;
        }
        report(host, "teleported to", {goal.position.x, goal.position.y, *z}, elapsed);
        placed = true;
        placed_at = now;
        percent = 95;
        return ToolResult::checking;
    }

    if (now - placed_at < settle_timeout &&
        !game.call<bool>(ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY, target))
        return ToolResult::checking;
    finish(host);
    return ToolResult::teleported;
}

void Teleport::cancel(vise::Host host) noexcept
{
    if (!pending())
        return;
    host.log(VISE_LOG_INFO, "Veyron: teleport cancelled");
    finish(host);
}

void Teleport::finish(vise::Host host) noexcept
{
    const NativeInvoker game(host);
    if (game.call<bool>(ENTITY::DOES_ENTITY_EXIST, target)) {
        vise::game::Entity(game, target).freeze_entity_position(false);
        if (placed && in_vehicle && goal.find_ground)
            vise::game::Vehicle(game, target).set_on_ground_properly(false, 0, false);
    }
    const vise::game::Streaming streaming(game);
    streaming.load_scene_stop();
    streaming.clear_focus();
    if (placed)
        back = origin;
    target = {};
    placed = false;
    percent = 0;
}

}
