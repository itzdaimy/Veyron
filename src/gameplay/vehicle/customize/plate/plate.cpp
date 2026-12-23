#include "plate.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/current.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static bool has_plate(NativeInvoker game, NativeHandle car) noexcept
{
    constexpr int no_plates = 3;
    const auto type = read_int(game, VEHICLE::GET_VEHICLE_PLATE_TYPE, car);
    return type && *type != no_plates;
}

ToolResult plate_problem(vise::Host host, Plates& plates) noexcept
{
    switch (plates.state(host)) {
    case Plates::State::ready: return ToolResult::none;
    case Plates::State::faulted: return ToolResult::plates_off;
    default: return ToolResult::needs_known_build;
    }
}

ToolResult set_plate(vise::Host host, Plates& plates, const PlateText& text) noexcept
{
    if (const auto problem = plate_problem(host, plates); problem != ToolResult::none)
        return problem;
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    NativeHandle car;
    const auto result = current_vehicle(game, ped, car);
    if (result != ToolResult::none)
        return result == ToolResult::no_vehicle ? ToolResult::plate_saved : result;
    if (!has_plate(game, car))
        return ToolResult::no_plate;
    return plates.write(host, car, text) ? ToolResult::plate_set : ToolResult::plate_refused;
}

void PlateFitter::begin(NativeHandle spawned, const PlateText& wanted, std::uint64_t now) noexcept
{
    car = wanted.empty() ? NativeHandle{} : spawned;
    text = wanted;
    next = now;
    deadline = now + watch_time;
}

ToolResult PlateFitter::update(vise::Host host, Plates& plates, std::uint64_t now) noexcept
{
    if (!active() || now < next)
        return ToolResult::none;
    next = now + check_interval;
    const NativeInvoker game(host);
    if (!game.call<bool>(ENTITY::DOES_ENTITY_EXIST, car)) {
        car = {};
        return ToolResult::none;
    }
    const bool last = now >= deadline;
    const bool plated = has_plate(game, car);
    bool fitted = true;
    if (plated && (last || plates.read(host, car) != text))
        fitted = plates.write(host, car, text);
    if (!last && plates.state(host) == Plates::State::ready)
        return ToolResult::none;
    car = {};
    return plated && !fitted ? ToolResult::plate_missed : ToolResult::none;
}

}
