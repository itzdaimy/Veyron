#include "appearance.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/vehicle/current.hpp"

#include <algorithm>
#include <cmath>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

ToolResult set_dirt(NativeInvoker game, NativeHandle ped, int level) noexcept
{
    NativeHandle car;
    if (const auto result = current_vehicle(game, ped, car); result != ToolResult::none)
        return result;
    const float amount = std::clamp(level, 0, int{dirtiest}) / static_cast<float>(dirtiest);
    return game.invoke_void(VEHICLE::SET_VEHICLE_DIRT_LEVEL, car, amount) ? ToolResult::none : ToolResult::unavailable;
}

ToolResult randomize_plate(NativeInvoker game, NativeHandle ped) noexcept
{
    NativeHandle car;
    if (const auto result = current_vehicle(game, ped, car); result != ToolResult::none)
        return result;
    return game.invoke_void(VEHICLE::_RESET_VEHICLE_NUMBER_PLATE_TEXT, car) ? ToolResult::plate_changed
                                                                          : ToolResult::unavailable;
}

std::uint8_t dirt_level(vise::Host host) noexcept
{
    const NativeInvoker game(host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    NativeHandle car;
    if (!available(game, ped) || current_vehicle(game, ped, car) != ToolResult::none)
        return unknown_dirt;
    const auto dirt = read_float(game, VEHICLE::GET_VEHICLE_DIRT_LEVEL, car);
    return dirt ? static_cast<std::uint8_t>(std::lround(std::clamp(*dirt, 0.f, 1.f) * dirtiest)) : unknown_dirt;
}

}
