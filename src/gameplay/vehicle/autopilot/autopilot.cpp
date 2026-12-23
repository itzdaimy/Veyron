#include "autopilot.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using vise::Vec3;
using namespace vise::natives;

static constexpr std::uint32_t follow_gps = 0x4000000;
static constexpr float arrival_distance = 15.f;
static constexpr float slow_distance = 80.f;
static constexpr float moved_waypoint = 25.f;
static constexpr float farthest_road = 120.f;
static constexpr float progress_step = 25.f;
static constexpr float past_the_end = 40.f;
static constexpr float bumper_distance = 6.5f;
static constexpr int slow_speed = 40;
static constexpr std::uint64_t brake_time = 4000;
static constexpr std::uint64_t reverse_time = 1500;
static constexpr std::uint64_t queue_patience = 45000;

static std::uint32_t driving_flags(DriveStyle style) noexcept
{
    return style == DriveStyle::fast ? 786468u : 786603u;
}

static std::uint64_t patience(DriveStyle style) noexcept
{
    return style == DriveStyle::fast ? 8000 : 25000;
}

static float flat_distance(Vec3 a, Vec3 b) noexcept
{
    return std::hypot(a.x - b.x, a.y - b.y);
}

static std::optional<Vec3> waypoint(NativeInvoker game) noexcept
{
    if (read_int(game, MAP::IS_WAYPOINT_ACTIVE).value_or(0) == 0)
        return std::nullopt;
    return read_vec3(game, MAP::_GET_WAYPOINT_COORDS);
}

static bool in_drivers_seat(NativeInvoker game, NativeHandle ped, NativeHandle car) noexcept
{
    return game.call<NativeHandle>(VEHICLE::GET_PED_IN_VEHICLE_SEAT, car, std::int32_t{-1}) == ped;
}

float Autopilot::distance_left(Vec3 from) const noexcept
{
    return std::min(flat_distance(from, road), flat_distance(from, goal));
}

float Autopilot::cruise_speed() const noexcept
{
    return (slowing ? std::min<int>(options.speed, slow_speed) : options.speed) / 3.6f;
}

ToolResult Autopilot::start(vise::Host host, DriveOptions chosen, std::uint64_t now) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    const auto used = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!used)
        return ToolResult::unavailable;
    if (!available(game, *used))
        return ToolResult::no_vehicle;
    if (!in_drivers_seat(game, ped, *used))
        return ToolResult::not_driving;
    if (!catalog::drives_on_roads(vise::game::Vehicle(game, *used).model_hash()))
        return ToolResult::cars_only;
    const auto target = waypoint(game);
    if (!target)
        return ToolResult::no_waypoint;
    const auto at = read_vec3(game, ENTITY::GET_ENTITY_COORDS, *used, true);
    if (!at)
        return ToolResult::unavailable;
    if (flat_distance(*at, *target) < arrival_distance)
        return ToolResult::arrived;

    driver = ped;
    car = *used;
    options = chosen;
    retries = 0;
    still_since = 0;
    started = now;
    next = 0;
    phase = Phase::driving;
    aim(game, *target, *at);
    give_task(game);
    return ToolResult::driving;
}

void Autopilot::aim(NativeInvoker game, Vec3 waypoint, Vec3 from) noexcept
{
    goal = road = waypoint;
    float nearest = farthest_road;
    for (const float height : {waypoint.z, from.z}) {
        const auto node = vise::game::Pathfind(game).closest_vehicle_node({waypoint.x, waypoint.y, height});
        if (node && flat_distance(node->pos, waypoint) < nearest) {
            nearest = flat_distance(node->pos, waypoint);
            road = node->pos;
        }
    }
    on_route = true;
    slowing = false;
    closest = progress_from = distance_left(from);
    wandering = 0;
    checked_at = 0;
}

void Autopilot::set_cruise_speed(NativeInvoker game) const noexcept
{
    game.invoke_void(TASK::SET_DRIVE_TASK_CRUISE_SPEED, driver, cruise_speed());
}

void Autopilot::give_task(NativeInvoker game) noexcept
{
    const auto flags = driving_flags(options.style) | (on_route ? follow_gps : 0);
    game.invoke_void(PED::SET_DRIVER_ABILITY, driver, 1.f);
    game.invoke_void(PED::SET_DRIVER_AGGRESSIVENESS, driver, options.style == DriveStyle::fast ? 0.5f : 0.f);
    if (on_route)
        game.invoke_void(TASK::TASK_VEHICLE_DRIVE_WANDER, driver, car, cruise_speed(), flags, true);
    else
        game.invoke_void(TASK::TASK_VEHICLE_DRIVE_TO_COORD, driver, car, road, cruise_speed(), std::int32_t{1},
                         std::uint32_t{0}, flags, arrival_distance / 2, -1.f);
    game.invoke_void(TASK::SET_DRIVE_TASK_DRIVING_STYLE, driver, flags);
    set_cruise_speed(game);
}

void Autopilot::stop(vise::Host host) noexcept
{
    if (!active())
        return;
    phase = Phase::idle;
    const NativeInvoker game(host);
    if (game.call<bool>(ENTITY::DOES_ENTITY_EXIST, driver))
        vise::game::Task(game).clear_ped_tasks(driver);
}

ToolResult Autopilot::finish(vise::Host host, ToolResult result) noexcept
{
    stop(host);
    return result;
}

ToolResult Autopilot::update(vise::Host host, DriveOptions chosen, bool steered, std::uint64_t now) noexcept
{
    if (!active())
        return ToolResult::none;
    if (steered && now - started >= steering_grace)
        return finish(host, ToolResult::took_over);
    if (now < next)
        return ToolResult::none;
    next = now + (phase == Phase::driving ? 250 : 100);

    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return finish(host, result);
    const NativeInvoker game(host);
    if (ped != driver || !available(game, car) || !in_drivers_seat(game, ped, car))
        return finish(host, ToolResult::left_seat);
    const auto at = read_vec3(game, ENTITY::GET_ENTITY_COORDS, car, true);
    const auto speed = read_float(game, ENTITY::GET_ENTITY_SPEED, car);
    if (!at || !speed)
        return finish(host, ToolResult::unavailable);

    if (phase == Phase::braking)
        return brake(host, *speed, now);
    const vise::game::Vehicle vehicle(game, car);
    if (phase == Phase::reversing) {
        if (now < phase_until && !vehicle_near(game, -bumper_distance)) {
            vehicle.set_forward_speed(-4.f);
            return ToolResult::none;
        }
        vehicle.set_forward_speed(0);
        phase = Phase::driving;
        still_since = 0;
        give_task(game);
        return ToolResult::none;
    }

    if (chosen != options) {
        const bool new_style = chosen.style != options.style;
        options = chosen;
        if (new_style)
            give_task(game);
        else
            set_cruise_speed(game);
    }
    return follow(host, {*at, *speed}, now);
}

ToolResult Autopilot::follow(vise::Host host, const Position& position, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const float left = distance_left(position.at);
    const auto target = waypoint(game);
    if (!target && left >= slow_distance)
        return finish(host, ToolResult::waypoint_gone);
    if (!target || left < arrival_distance) {
        arrive(game, now);
        return ToolResult::none;
    }
    if (flat_distance(*target, goal) > moved_waypoint) {
        aim(game, *target, position.at);
        retries = 0;
        still_since = 0;
        give_task(game);
        return ToolResult::none;
    }
    if (on_route && lost(left, position.speed, now)) {
        on_route = false;
        still_since = 0;
        give_task(game);
        return ToolResult::none;
    }
    if (!slowing && left < slow_distance) {
        slowing = true;
        set_cruise_speed(game);
    }
    if (position.speed < 0.5f)
        return wait_or_reverse(host, now);
    still_since = 0;
    if (position.speed > 5.f)
        retries = 0;
    return ToolResult::none;
}

bool Autopilot::lost(float left, float speed, std::uint64_t now) noexcept
{
    const auto elapsed = checked_at ? std::min<std::uint64_t>(now - checked_at, 1000) : 0;
    checked_at = now;
    closest = std::min(closest, left);
    if (left < progress_from - progress_step) {
        progress_from = left;
        wandering = 0;
    } else if (speed >= 3.f) {
        wandering += elapsed;
    }
    return wandering >= progress_timeout || (closest < slow_distance && left > closest + past_the_end);
}

bool Autopilot::vehicle_near(NativeInvoker game, float ahead) const noexcept
{
    const auto at = read_vec3(game, ENTITY::GET_ENTITY_COORDS, car, true);
    const auto forward = read_vec3(game, ENTITY::GET_ENTITY_FORWARD_VECTOR, car);
    if (!at || !forward)
        return false;
    const Vec3 spot{at->x + forward->x * ahead, at->y + forward->y * ahead, at->z};
    const auto other = game.call<NativeHandle>(VEHICLE::GET_CLOSEST_VEHICLE, spot, 4.5f, std::uint64_t{0},
                                               std::int32_t{71});
    return other.valid() && other != car;
}

ToolResult Autopilot::wait_or_reverse(vise::Host host, std::uint64_t now) noexcept
{
    if (!still_since) {
        still_since = now;
        return ToolResult::none;
    }
    const NativeInvoker game(host);
    const bool queued = vehicle_near(game, bumper_distance);
    if (now - still_since < (queued ? queue_patience : patience(options.style)))
        return ToolResult::none;
    if (++retries > most_retries)
        return finish(host, ToolResult::stuck);
    if (queued || vehicle_near(game, -bumper_distance)) {
        still_since = now;
        give_task(game);
        return ToolResult::none;
    }
    vise::game::Task(game).clear_ped_tasks(driver);
    phase = Phase::reversing;
    phase_until = now + reverse_time;
    return ToolResult::none;
}

void Autopilot::arrive(NativeInvoker game, std::uint64_t now) noexcept
{
    vise::game::Task(game).clear_ped_tasks(driver);
    phase = Phase::braking;
    phase_until = now + brake_time;
}

ToolResult Autopilot::brake(vise::Host host, float speed, std::uint64_t now) noexcept
{
    const vise::game::Vehicle vehicle(NativeInvoker(host), car);
    if (speed >= 1.f && now < phase_until) {
        vehicle.set_forward_speed(speed * 0.75f);
        return ToolResult::none;
    }
    vehicle.set_forward_speed(0);
    return finish(host, ToolResult::arrived);
}

}
