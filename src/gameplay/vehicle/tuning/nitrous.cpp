#include "nitrous.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::uint32_t boost_slot = 0xCF237743;
static constexpr std::uint32_t basic_nitrous = 0x587B20F4;
static constexpr float tank_size = 100.f;
static constexpr std::uint64_t fitting_time = 1000;

static std::optional<std::uint32_t> boost_part(NativeInvoker game, NativeHandle car) noexcept
{
    const auto answer = read_int(game, VEHICLE::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE, car, boost_slot);
    const auto part = static_cast<std::uint32_t>(answer.value_or(0));
    if (!answer || part == boost_slot)
        return std::nullopt;
    return part;
}

void Nitrous::fill(NativeInvoker game, NativeHandle car, std::uint64_t now) noexcept
{
    if (!game.call<bool>(VEHICLE::_HAS_NITROUS, car)) {
        if (!fitted && !own_tank && !boost_part(game, car).value_or(0)) {
            fitted = game.invoke_void(VEHICLE::_ADD_MOD_ITEM_TO_VEHICLE, car, basic_nitrous, false);
            fitted_at = now;
            return;
        }
        if (fitted && now - fitted_at < fitting_time)
            return;
        if (!own_tank)
            own_tank = game.invoke_void(VEHICLE::_OVERRIDE_NITROUS_CAPACITY, car, tank_size);
    }
    game.invoke_void(VEHICLE::_SET_NITROUS_LEVEL, car, 1.f);
}

void Nitrous::take_back(NativeInvoker game, NativeHandle car) noexcept
{
    if (own_tank)
        game.invoke_void(VEHICLE::_OVERRIDE_NITROUS_CAPACITY, car, 0.f);
    if (fitted && boost_part(game, car).value_or(basic_nitrous) == basic_nitrous)
        game.invoke_void(VEHICLE::_REMOVE_MOD_ITEM_FROM_VEHICLE, car, basic_nitrous);
    *this = {};
}

}
