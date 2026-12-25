#include "squad.hpp"
#include "loyalty.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/health.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/weapons/ammo.hpp"

#include <numbers>

namespace veyron {

using vise::NativeHandle;
using vise::Vec3;
using vise::game::NativeInvoker;
using namespace vise::natives;

static constexpr std::uint8_t most_tries = 6;
static constexpr std::uint64_t retry_time = 1000;
static constexpr std::uint64_t fight_memory = 10000;

static constexpr std::array<std::uint32_t, guard_weapon_names.size()> weapon_hashes{
    0, 0x5875B5DC, 0x9B877501, 0x298D4E30, 0x8A47693C
};

static float distance(Vec3 a, Vec3 b) noexcept
{
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}

static std::optional<Vec3> position_of(NativeInvoker game, NativeHandle entity) noexcept
{
    return read_vec3(game, ENTITY::GET_ENTITY_COORDS, entity, true);
}

static bool exists(NativeInvoker game, NativeHandle entity) noexcept
{
    return game.call<bool>(ENTITY::DOES_ENTITY_EXIST, entity);
}

static Vec3 place_behind(Vec3 center, float heading, float away, int place) noexcept
{
    constexpr float spread = 0.55f;
    const float angle = heading + std::numbers::pi_v<float> + static_cast<float>(place - most_guards / 2) * spread;
    return {center.x - std::sin(angle) * away, center.y + std::cos(angle) * away, center.z};
}

static std::optional<Vec3> stand_on_ground(NativeInvoker game, Vec3 position) noexcept
{
    constexpr float step = 2.5f;
    constexpr float hip_height = 1.05f;
    const auto ground = vise::game::World(game).get_ground_z({position.x, position.y, position.z + step});
    if (!ground || std::fabs(*ground - position.z) > step)
        return std::nullopt;
    return Vec3{position.x, position.y, *ground + hip_height};
}

static std::optional<std::int32_t> free_seat(NativeInvoker game, NativeHandle car, int from) noexcept
{
    const int seats = read_int(game, VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS, car).value_or(0);
    for (std::int32_t seat = from; seat < seats; ++seat) {
        if (read_int(game, VEHICLE::IS_VEHICLE_SEAT_FREE, car, seat).value_or(0) == 1)
            return seat;
    }
    return std::nullopt;
}

static bool take_seat(NativeInvoker game, NativeHandle ped, NativeHandle car, int& from) noexcept
{
    const auto seat = free_seat(game, car, from);
    if (!seat)
        return false;
    from = *seat + 1;
    return vise::game::Task(game).warp_ped_into_vehicle(ped, car, *seat);
}

std::optional<Squad::Area> Squad::area(NativeInvoker game, NativeHandle ped) const noexcept
{
    const auto car = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    const auto center = position_of(game, ped);
    const auto heading = read_float(game, ENTITY::GET_ENTITY_HEADING, ped);
    if (!car || !center || !heading)
        return std::nullopt;
    return Area{*center, *heading, car->valid() ? 4.5f : 2.5f, *car};
}

int Squad::free_place(NativeInvoker game, const Area& around) const noexcept
{
    constexpr float elbow_room = 1.2f;
    for (int place = 0; place < most_guards; ++place) {
        const auto spot = place_behind(around.center, around.heading, around.distance, place);
        bool taken = false;
        for (int i = 0; i < count && !taken; ++i) {
            const auto position = position_of(game, guards[i].ped);
            taken = position && distance(*position, spot) < elbow_room;
        }
        if (!taken)
            return place;
    }
    return count;
}

ToolResult Squad::hire(vise::Host host, const GuardOptions& options, std::uint64_t now) noexcept
{
    if (hiring())
        return ToolResult::hiring;
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    if (count == most_guards)
        return ToolResult::guards_full;
    const NativeInvoker game(host);
    const auto around = area(game, ped);
    if (!around || (count && ped != leader))
        return ToolResult::unavailable;
    const auto spot = stand_on_ground(
        game, place_behind(around->center, around->heading, around->distance, free_place(game, *around)));
    if (!spot)
        return ToolResult::no_ground;
    leader = ped;
    return recruiter.start(host, options.kind, *spot, around->heading, now);
}

ToolResult Squad::update(vise::Host host, const GuardOptions& options, bool settled, std::uint64_t now) noexcept
{
    const bool waiting = hiring();
    if (!waiting && (!count || now < next_check))
        return ToolResult::none;
    NativeHandle ped;
    const auto state = check_player(host, ped);
    const bool switching = read_int(NativeInvoker(host), STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS).value_or(0) != 0;
    if (state == ToolResult::in_mission || switching || (state == ToolResult::none && ped != leader)) {
        release(host);
        return !waiting ? ToolResult::none : state == ToolResult::none ? ToolResult::guard_missing : state;
    }
    if (state != ToolResult::none) {
        recruiter.cancel(host);
        return waiting ? state : ToolResult::none;
    }
    const auto news = recruit(host, now);
    if (now < next_check)
        return news;
    next_check = now + check_interval;
    const auto trouble = look_after(host, options, settled, now);
    return news == ToolResult::none ? trouble : news;
}

ToolResult Squad::recruit(vise::Host host, std::uint64_t now) noexcept
{
    std::array<NativeHandle, most_guards + 1> known{leader};
    for (int i = 0; i < count; ++i)
        known[i + 1] = guards[i].ped;
    const auto result = recruiter.update(host, std::span(known).first(count + 1), now);
    if (result != ToolResult::guard_hired)
        return result;
    const NativeInvoker game(host);
    auto ped = recruiter.hired();
    if (is_police(game, ped)) {
        vise::game::Ped::delete_ped(game, ped, true);
        return ToolResult::guard_is_police;
    }
    enlist(game, leader, ped);
    guards[count++] = {.ped = ped};
    return result;
}

ToolResult Squad::look_after(vise::Host host, const GuardOptions& options, bool settled, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const auto around = area(game, leader);
    auto news = ToolResult::none;
    int seat = 0;
    for (int i = count - 1; i >= 0; --i) {
        auto& guard = guards[i];
        if (!exists(game, guard.ped) || read_int(game, ENTITY::IS_ENTITY_DEAD, guard.ped).value_or(0) != 0) {
            drop(game, i);
            continue;
        }
        keep_loyal(game, leader, guard.ped);
        if (options.god_mode || guard.protected_now)
            vise::game::Entity(game, guard.ped).set_invincible(options.god_mode);
        guard.protected_now = options.god_mode;
        if (game.call<bool>(PED::IS_PED_SHOOTING, guard.ped))
            guard.fought_at = now;
        if (settled && around)
            keep_close(game, guard, *around, seat, now);
        else
            guard.apart_since = 0;
        if (const auto result = arm(host, guard, options.weapon, now); result != ToolResult::none)
            news = result;
    }
    return news;
}

void Squad::keep_close(NativeInvoker game, Guard& guard, const Area& around, int& seat, std::uint64_t now) noexcept
{
    const auto ride = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, guard.ped, false);
    const auto position = position_of(game, guard.ped);
    if (!ride || !position)
        return;
    if (*ride == around.car)
        guard.apart_since = 0;
    else if (!guard.apart_since)
        guard.apart_since = now;
    const bool waited = guard.apart_since && now - guard.apart_since >= seat_patience;
    if (around.car.valid()) {
        if (waited && take_seat(game, guard.ped, around.car, seat))
            guard.apart_since = now;
        return;
    }
    const bool fighting = guard.fought_at && now - guard.fought_at < fight_memory;
    if (distance(*position, around.center) > too_far && !fighting) {
        const int place = static_cast<int>(&guard - guards.data());
        const auto spot = stand_on_ground(game, place_behind(around.center, around.heading, around.distance, place));
        if (spot)
            vise::game::Entity(game, guard.ped).teleport(*spot, around.heading);
    } else if (waited) {
        vise::game::Task(game).leave_any_vehicle(guard.ped);
        guard.apart_since = now;
    }
}

ToolResult Squad::arm(vise::Host host, Guard& guard, GuardWeapon weapon, std::uint64_t now) noexcept
{
    constexpr std::int32_t only_if_room = 0;
    constexpr std::int32_t swap_and_remove = 2;
    if (guard.weapon != weapon) {
        guard.weapon = weapon;
        guard.tries = 0;
        guard.armed = false;
        guard.next_try = 0;
    }
    if (weapon == GuardWeapon::own || guard.armed || guard.tries > most_tries || now < guard.next_try)
        return ToolResult::none;

    const NativeInvoker game(host);
    const auto hash = weapon_hashes[static_cast<std::size_t>(weapon)];
    if (carrying(game, guard.ped, hash)) {
        fill_ammo(game, guard.ped, hash);
        vise::game::Weapon(game).equip(guard.ped, hash);
        guard.armed = true;
        return ToolResult::none;
    }
    if (!give_native && host.resolve_native_name("VISE::_GIVE_ITEM_TO_PED", &give_native) != VISE_OK)
        give_native = 0;
    if (!give_native || guard.tries == most_tries) {
        guard.tries = most_tries + 1;
        return ToolResult::guard_unarmed;
    }
    const auto fit = guard.tries < most_tries / 2 ? only_if_room : swap_and_remove;
    read_int(game, give_native, guard.ped, hash, std::int32_t{1}, fit);
    ++guard.tries;
    guard.next_try = now + retry_time;
    return ToolResult::none;
}

ToolResult Squad::bring(vise::Host host) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    if (!count)
        return ToolResult::no_guards;
    const NativeInvoker game(host);
    const auto around = area(game, ped);
    if (!around)
        return ToolResult::unavailable;
    int seat = 0;
    int moved = 0;
    for (int i = 0; i < count; ++i) {
        const auto guard = guards[i].ped;
        const auto ride = game.call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, guard, false);
        if (around->car.valid() && (ride == around->car || take_seat(game, guard, around->car, seat))) {
            ++moved;
            continue;
        }
        const auto spot = stand_on_ground(game, place_behind(around->center, around->heading, around->distance, i));
        if (spot && vise::game::Entity(game, guard).teleport(*spot, around->heading))
            ++moved;
    }
    return moved ? ToolResult::guards_brought : ToolResult::no_ground;
}

ToolResult Squad::heal(vise::Host host) noexcept
{
    if (!count)
        return ToolResult::no_guards;
    const NativeInvoker game(host);
    bool healed = true;
    for (int i = 0; i < count; ++i)
        healed = veyron::heal(game, guards[i].ped) == ToolResult::healed && healed;
    return healed ? ToolResult::guards_healed : ToolResult::unconfirmed;
}

ToolResult Squad::dismiss(vise::Host host) noexcept
{
    if (!count && !hiring())
        return ToolResult::no_guards;
    recruiter.cancel(host);
    const NativeInvoker game(host);
    for (int i = 0; i < count; ++i) {
        if (exists(game, guards[i].ped))
            vise::game::Ped::delete_ped(game, guards[i].ped, true);
    }
    guards = {};
    count = 0;
    return ToolResult::guards_gone;
}

void Squad::drop(NativeInvoker game, int index) noexcept
{
    if (exists(game, guards[index].ped))
        let_go(game, guards[index].ped);
    for (int i = index + 1; i < count; ++i)
        guards[i - 1] = guards[i];
    guards[--count] = {};
}

void Squad::release(vise::Host host) noexcept
{
    recruiter.cancel(host);
    const NativeInvoker game(host);
    while (count)
        drop(game, count - 1);
}

}
