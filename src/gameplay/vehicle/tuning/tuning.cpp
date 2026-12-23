#include "tuning.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::uint64_t refuel_interval = 5000;

static bool set_power(NativeInvoker game, NativeHandle car, int percent) noexcept
{
    return game.invoke_void(VEHICLE::SET_VEHICLE_CHEAT_POWER_INCREASE, car, percent / 100.f);
}

static bool set_top_speed(NativeInvoker game, NativeHandle car, int extra_percent) noexcept
{
    return game.invoke_void(VEHICLE::MODIFY_VEHICLE_TOP_SPEED, car, static_cast<float>(extra_percent));
}

static bool set_drift(NativeInvoker game, NativeHandle car, bool on) noexcept
{
    return game.invoke_void(VEHICLE::SET_VEHICLE_REDUCE_GRIP, car, on);
}

static bool set_bulletproof_tires(NativeInvoker game, NativeHandle car, bool on) noexcept
{
    return game.invoke_void(VEHICLE::SET_VEHICLE_TYRES_CAN_BURST, car, !on);
}

static bool set_lowest_fuel(NativeInvoker game, NativeHandle car, float level) noexcept
{
    return game.invoke_void(VEHICLE::_SET_MIN_PETROL_LEVEL_FRACTION, car, level);
}

static ToggleSet extras_from(ToggleSet toggles) noexcept
{
    auto extras = toggles & (bit(Toggle::drift_mode) | bit(Toggle::nitrous) | bit(Toggle::bulletproof_tires) |
                             bit(Toggle::infinite_fuel));
    if (toggles & bit(Toggle::vehicle_god_mode))
        extras |= bit(Toggle::bulletproof_tires);
    return extras;
}

void Tuning::update(vise::Host host, const TuningOptions& options, ToggleSet toggles, std::uint64_t now) noexcept
{
    const Setup setup{options, extras_from(toggles)};
    if (setup == Setup{} && !car.valid()) {
        requested = {};
        return;
    }
    const NativeInvoker game(host);
    if (setup == requested && now < next) {
        if (applied.options.power != TuningOptions{}.power && available(game, car))
            set_power(game, car, applied.options.power);
        return;
    }
    requested = setup;
    next = now + 250;

    NativeHandle current{};
    if (setup != Setup{}) {
        const auto ped = vise::game::Player::local(game).ped_handle();
        if (!available(game, ped))
            return;
        const auto used = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, ped, false);
        if (!used)
            return;
        if (available(game, *used))
            current = *used;
    }
    if (current != car)
        move_to(game, current);
    if (!car.valid())
        return;

    if (set_power(game, car, options.power))
        applied.options.power = options.power;
    if (options.top_speed != applied.options.top_speed && set_top_speed(game, car, options.top_speed))
        applied.options.top_speed = options.top_speed;
    remove_extras(game, applied.extras & ~setup.extras);
    apply_extras(game, setup, now);
}

void Tuning::apply_extras(NativeInvoker game, const Setup& wanted, std::uint64_t now) noexcept
{
    if (wanted.has(Toggle::drift_mode) && !applied.has(Toggle::drift_mode) && set_drift(game, car, true))
        applied.extras |= bit(Toggle::drift_mode);
    if (wanted.has(Toggle::bulletproof_tires) && set_bulletproof_tires(game, car, true))
        applied.extras |= bit(Toggle::bulletproof_tires);
    if (wanted.has(Toggle::infinite_fuel) && (!applied.has(Toggle::infinite_fuel) || now >= fuel_at) &&
        set_lowest_fuel(game, car, 1.f)) {
        applied.extras |= bit(Toggle::infinite_fuel);
        fuel_at = now + refuel_interval;
    }
    if (wanted.has(Toggle::nitrous)) {
        nitrous.fill(game, car, now);
        applied.extras |= bit(Toggle::nitrous);
    }
}

void Tuning::remove_extras(NativeInvoker game, ToggleSet extras) noexcept
{
    if (extras & bit(Toggle::drift_mode))
        set_drift(game, car, false);
    if (extras & bit(Toggle::bulletproof_tires))
        set_bulletproof_tires(game, car, false);
    if (extras & bit(Toggle::infinite_fuel))
        set_lowest_fuel(game, car, 0.f);
    if (extras & bit(Toggle::nitrous))
        nitrous.take_back(game, car);
    applied.extras &= ~extras;
}

void Tuning::move_to(NativeInvoker game, NativeHandle target) noexcept
{
    if (car.valid() && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, car)) {
        const Setup standard;
        if (applied.options.power != standard.options.power)
            set_power(game, car, standard.options.power);
        if (applied.options.top_speed)
            set_top_speed(game, car, standard.options.top_speed);
        remove_extras(game, applied.extras);
    }
    car = target;
    applied = {};
    nitrous = {};
}

}
