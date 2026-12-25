#include "tools.hpp"
#include "game/memory/image.hpp"
#include "law/record/record.hpp"
#include "natives.hpp"
#include "player/health.hpp"
#include "player/player.hpp"
#include "vehicle/current.hpp"
#include "vehicle/customize/appearance.hpp"
#include "vehicle/repair.hpp"
#include "weapons/ammo.hpp"
#include "weapons/weapons.hpp"

#include <vise_game.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace veyron {

using vise::game::NativeInvoker;
using vise::game::Vehicle;
using vise::NativeHandle;
using namespace vise::natives;

static ToolResult wash(NativeInvoker game, NativeHandle ped) noexcept
{
    NativeHandle handle;
    if (const auto result = current_vehicle(game, ped, handle); result != ToolResult::none)
        return result;
    return Vehicle(game, handle).wash() ? ToolResult::washed : ToolResult::unavailable;
}

static ToolResult repair(NativeInvoker game, NativeHandle ped) noexcept
{
    NativeHandle handle;
    if (const auto result = current_vehicle(game, ped, handle); result != ToolResult::none)
        return result;

    return repair_vehicle(Vehicle(game, handle));
}

ToolResult Gameplay::clear_wanted(vise::Host host, NativeHandle ped, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const auto level = read_int(game, PLAYER::GET_PLAYER_WANTED_LEVEL, ped);
    if (!level || *level < 0 || *level > vise::game::Player::kMaxWantedLevel)
        return ToolResult::unavailable;
    if (*level && !game.invoke_void(PLAYER::CLEAR_PLAYER_WANTED_LEVEL, ped))
        return ToolResult::unavailable;

    player = ped;
    had_stars = *level > 0;
    started = now;
    check_at = now + (had_stars ? 500 : 0);
    retried = false;
    searched = false;
    return ToolResult::checking;
}

static ToolResult set_time(NativeInvoker game, int hour) noexcept
{
    if (hour < 0 || hour > 23 || !game.invoke_void(CLOCK::SET_CLOCK_TIME, hour, 0, 0, false))
        return ToolResult::unavailable;
    return read_int(game, CLOCK::GET_CLOCK_HOURS) == hour && read_int(game, CLOCK::GET_CLOCK_MINUTES) == 0
        ? ToolResult::time_set : ToolResult::unconfirmed;
}

static ToolResult set_wanted(NativeInvoker game, NativeHandle ped, int stars) noexcept
{
    constexpr int most = vise::game::Player::kMaxWantedLevel;
    if (stars < 1 || stars > most || !game.invoke_void(PLAYER::SET_PLAYER_WANTED_LEVEL, ped, stars))
        return ToolResult::unavailable;
    const int cap = read_int(game, PLAYER::GET_MAX_WANTED_LEVEL).value_or(most);
    return read_int(game, PLAYER::GET_PLAYER_WANTED_LEVEL, ped) == std::min(stars, cap)
        ? ToolResult::wanted_set : ToolResult::unconfirmed;
}

ToolResult Gameplay::go_to_car(vise::Host host, NativeHandle ped, std::uint64_t now) noexcept
{
    constexpr float door_distance = 2.5f;
    const NativeInvoker game(host);
    NativeHandle found;
    if (const auto result = car.find(game, ped, found); result != ToolResult::none)
        return result;
    const auto position = read_vec3(game, ENTITY::GET_ENTITY_COORDS, found, true);
    const auto heading = read_float(game, ENTITY::GET_ENTITY_HEADING, found);
    if (!position || !heading)
        return ToolResult::unavailable;
    return travel.to_spot(host, ped, {position->x - std::cos(*heading) * door_distance,
                                      position->y - std::sin(*heading) * door_distance, position->z + 1.f},
                          *heading, now);
}

static bool works_in_missions(Tool tool) noexcept
{
    return tool == Tool::heal || tool == Tool::armor || tool == Tool::refill_ammo || tool == Tool::fill_all_ammo;
}

ToolResult Gameplay::run(vise::Host host, Tool tool, int choice, std::uint64_t now) noexcept
{
    if (pending())
        return ToolResult::checking;
    NativeHandle ped;
    if (auto result = check_player(host, ped, works_in_missions(tool)); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    switch (tool) {
    case Tool::none: return ToolResult::none;
    case Tool::repair: return repair(game, ped);
    case Tool::wash: return wash(game, ped);
    case Tool::clear_wanted: return clear_wanted(host, ped, now);
    case Tool::set_time: return set_time(game, choice);
    case Tool::waypoint: return travel.to_waypoint(host, ped, now);
    case Tool::location: return travel.to_landmark(host, ped, choice, now);
    case Tool::place: return travel.to_place(host, ped, choice, now);
    case Tool::undo_teleport: return travel.undo(host, ped, now);
    case Tool::to_my_car: return go_to_car(host, ped, now);
    case Tool::bring_car: return car.bring(host, ped, now);
    case Tool::heal: return heal(game, ped);
    case Tool::set_wanted: return set_wanted(game, ped, choice);
    case Tool::armor: return refill_armor(game, ped) ? ToolResult::armor_filled : ToolResult::unavailable;
    case Tool::refill_ammo: return refill_ammo(game, ped);
    case Tool::fill_all_ammo: return fill_all_ammo(game, ped);
    case Tool::set_weather: return weather.begin(host, choice, now);
    case Tool::set_dirt: return set_dirt(game, ped, choice);
    case Tool::random_plate: return randomize_plate(game, ped);
    case Tool::clean_record: return clean_record(game, ped);
    case Tool::set_temper: return set_temper(game, static_cast<Temper>(choice));
    default: break;
    }
    return ToolResult::unavailable;
}

ToolResult Gameplay::land_below(vise::Host host, vise::Vec3 position, std::uint64_t now) noexcept
{
    if (pending())
        return ToolResult::checking;
    NativeHandle ped;
    const auto result = check_player(host, ped);
    return result == ToolResult::none ? travel.to_ground_below(host, ped, position, now) : result;
}

ToolResult Gameplay::go_to(vise::Host host, const SavedSpot& spot, std::uint64_t now) noexcept
{
    if (pending())
        return ToolResult::checking;
    NativeHandle ped;
    const auto result = check_player(host, ped);
    return result == ToolResult::none ? travel.to_spot(host, ped, {spot.x, spot.y, spot.z}, spot.heading, now) : result;
}

ToolResult Gameplay::update(vise::Host host, std::uint64_t now) noexcept
{
    if (travel.pending())
        return travel.update(host, now);
    if (weather.pending())
        return weather.update(host, now);
    if (car.pending())
        return car.update(host, now);
    if (!player.valid())
        return ToolResult::none;
    if (now - started >= 6000) {
        host.log(VISE_LOG_WARN, "Veyron: heat check timed out");
        stop_heat_check();
        return ToolResult::timed_out;
    }
    if (now < check_at || heat.busy())
        return ToolResult::checking;

    const auto result = check_wanted(host, now);
    if (result != ToolResult::checking)
        stop_heat_check();
    return result;
}

ToolResult Gameplay::check_wanted(vise::Host host, std::uint64_t now) noexcept
{
    NativeHandle ped;
    if (auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    if (player != ped)
        return ToolResult::no_player;

    const NativeInvoker game(host);
    const auto stars = read_int(game, PLAYER::GET_PLAYER_WANTED_LEVEL, ped);
    if (!stars || *stars < 0 || *stars > vise::game::Player::kMaxWantedLevel)
        return ToolResult::unconfirmed;
    if (*stars) {
        if (heat.running() || retried || !had_stars || !game.invoke_void(PLAYER::CLEAR_PLAYER_WANTED_LEVEL, ped))
            return ToolResult::unconfirmed;
        retried = true;
        check_at = now + 500;
        return ToolResult::checking;
    }

    if (!heat.running()) {
        if (!memory::known_image(host) || !heat.start())
            return ToolResult::heat_unavailable;
        host.log(VISE_LOG_INFO, "Veyron: checking residual heat");
        return ToolResult::checking;
    }
    const auto refused = heat.refused();
    const auto changed = heat.clear();
    char summary[128];
    std::snprintf(summary, sizeof(summary), "Veyron: heat check finished in %llu ms, records cleared %d, not recognized %d",
                  now - started, changed, refused);
    host.log(VISE_LOG_INFO, summary);
    if (changed == 0 && had_stars && !searched) {
        searched = true;
        heat.cancel();
        check_at = now + 1500;
        return ToolResult::checking;
    }
    if (changed < 0)
        return ToolResult::heat_unavailable;
    if (changed == 0)
        return had_stars ? ToolResult::stars_only : ToolResult::no_wanted;
    return ToolResult::cleared;
}

}
