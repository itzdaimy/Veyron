#include "valet.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/current.hpp"

#include <utility>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr FittedPart lent_part{0xCF237743, 0x587B20F4};

static ToolResult find_known_car(vise::Host host, NativeHandle& car, std::uint16_t& vehicle) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    if (const auto result = current_vehicle(game, ped, car); result != ToolResult::none)
        return result;
    vehicle = catalog::find_hash(game.call<std::uint64_t>(ENTITY::GET_ENTITY_MODEL, car));
    return ToolResult::none;
}

ToolResult look_over(vise::Host host, CarTools& tools, bool lent_nitrous, SavedCar& saved) noexcept
{
    if (const auto result = tools.workshop.problem(host); result != ToolResult::none)
        return result;
    NativeHandle car;
    saved = {};
    if (const auto result = find_known_car(host, car, saved.vehicle); result != ToolResult::none)
        return result;
    if (saved.vehicle == catalog::no_vehicle)
        return ToolResult::cant_save;
    if (tools.workshop.busy())
        return ToolResult::still_fitting;
    for (auto item : tools.workshop.everything_on(host, car).view()) {
        if (lent_nitrous && item == lent_part)
            item.part = 0;
        saved.parts.add(item);
    }
    saved.plate = tools.plates.read(host, car);
    saved.stance = tools.stance.of(car);
    saved.dirt = dirt_level(host);
    return saved.parts.count ? ToolResult::none : ToolResult::cant_save;
}

void Valet::expect(const SavedCar& saved) noexcept
{
    order = saved;
    waiting = true;
    car = {};
}

void Valet::forget() noexcept
{
    waiting = false;
}

ToolResult Valet::begin(vise::Host host, CarTools& tools, NativeHandle target, bool remember) noexcept
{
    const auto result = tools.workshop.put_on(host, target, order.parts, remember);
    car = result == ToolResult::fitting ? target : NativeHandle{};
    return result;
}

ToolResult Valet::deliver(vise::Host host, CarTools& tools, NativeHandle spawned) noexcept
{
    waiting = false;
    return begin(host, tools, spawned, false);
}

ToolResult Valet::put_on(vise::Host host, CarTools& tools, const SavedCar& saved) noexcept
{
    NativeHandle target;
    std::uint16_t vehicle = catalog::no_vehicle;
    if (const auto result = find_known_car(host, target, vehicle); result != ToolResult::none)
        return result;
    if (vehicle != saved.vehicle)
        return ToolResult::wrong_model;
    order = saved;
    return begin(host, tools, target, true);
}

void Valet::finish(vise::Host host, CarTools& tools, std::uint64_t now) noexcept
{
    const auto target = std::exchange(car, {});
    const NativeInvoker game(host);
    if (!target.valid() || !game.call<bool>(ENTITY::DOES_ENTITY_EXIST, target))
        return;
    if (order.stance != tools.stance.of(target))
        tools.stance.set(host, target, order.stance, now);
    if (order.dirt != unknown_dirt)
        game.invoke_void(VEHICLE::SET_VEHICLE_DIRT_LEVEL, target, order.dirt / static_cast<float>(dirtiest));
    tools.fitter.begin(target, order.plate, now);
}

}
