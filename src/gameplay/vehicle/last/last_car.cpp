#include "last_car.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/vehicle/spawn/placement.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

void LastCar::remember(NativeInvoker game, NativeHandle handle) noexcept
{
    car = handle;
    model = vise::game::Vehicle(game, handle).model_hash();
}

void LastCar::watch(vise::Host host, std::uint64_t now) noexcept
{
    if (next && now < next)
        return;
    const bool first = !next;
    next = now + watch_interval;
    if (first)
        return;
    const NativeInvoker game(host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    if (!ped.valid())
        return;
    const auto used = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (used && used->valid() && *used != car)
        remember(game, *used);
}

ToolResult LastCar::find(NativeInvoker game, NativeHandle ped, NativeHandle& found) noexcept
{
    const auto used = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!used)
        return ToolResult::unavailable;
    if (used->valid())
        return ToolResult::on_foot_only;
    if (!car.valid()) {
        const auto last = game.try_call<NativeHandle>(PLAYER::GET_PLAYERS_LAST_VEHICLE);
        if (!last || !last->valid())
            return ToolResult::no_last_car;
        remember(game, *last);
    }
    if (!available(game, car))
        return ToolResult::car_gone;
    const auto driver = game.try_call<NativeHandle>(VEHICLE::GET_PED_IN_VEHICLE_SEAT, car, std::int32_t{-1});
    if (!driver)
        return ToolResult::unavailable;
    if (driver->valid())
        return ToolResult::car_taken;
    found = car;
    return ToolResult::none;
}

ToolResult LastCar::bring(vise::Host host, NativeHandle ped, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    NativeHandle found;
    const auto result = find(game, ped, found);
    if ((result == ToolResult::none || result == ToolResult::car_gone) && !catalog::drives_on_roads(model))
        return ToolResult::go_there_instead;
    if (result != ToolResult::none)
        return result;

    const auto position = read_vec3(game, ENTITY::GET_ENTITY_COORDS, ped, true);
    const auto heading = read_float(game, ENTITY::GET_ENTITY_HEADING, ped);
    const vise::game::Entity entity(game, found);
    if (!position || !heading || !entity.freeze_entity_position(true))
        return ToolResult::unavailable;
    const auto spot = place_ahead(*position, *heading, false);
    if (!entity.teleport(spot.position, spot.heading)) {
        entity.freeze_entity_position(false);
        return ToolResult::unavailable;
    }
    moving = found;
    moved_at = now;
    return ToolResult::checking;
}

ToolResult LastCar::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!pending())
        return ToolResult::none;
    const NativeInvoker game(host);
    if (!game.call<bool>(ENTITY::DOES_ENTITY_EXIST, moving)) {
        moving = {};
        return ToolResult::car_gone;
    }
    if (now - moved_at < settle_time && !game.call<bool>(ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY, moving))
        return ToolResult::checking;
    cancel(host);
    return ToolResult::car_brought;
}

void LastCar::cancel(vise::Host host) noexcept
{
    if (!pending())
        return;
    const vise::game::Vehicle vehicle(NativeInvoker(host), moving);
    vehicle.freeze_entity_position(false);
    vehicle.set_on_ground_properly(false, 0, false);
    moving = {};
}

}
