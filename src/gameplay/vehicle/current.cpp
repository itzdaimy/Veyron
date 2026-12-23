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

}
