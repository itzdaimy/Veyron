#include "current.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

ToolResult current_vehicle(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::NativeHandle& vehicle) noexcept
{
    const auto handle = game.try_call<vise::NativeHandle>(vise::natives::PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!handle)
        return ToolResult::unavailable;
    if (!handle->valid())
        return ToolResult::no_vehicle;
    if (!available(game, *handle))
        return ToolResult::unavailable;
    vehicle = *handle;
    return ToolResult::none;
}

std::optional<vise::NativeHandle> body_of(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept
{
    const auto car = game.try_call<vise::NativeHandle>(vise::natives::PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!car)
        return std::nullopt;
    return car->valid() && game.call<bool>(vise::natives::ENTITY::DOES_ENTITY_EXIST, *car) ? *car : ped;
}

}
