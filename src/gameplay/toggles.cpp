#include "toggles.hpp"
#include "natives.hpp"
#include "vehicle/repair.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr ToggleSet vehicle_toggles = bit(Toggle::vehicle_god_mode) | bit(Toggle::auto_flip);

void Toggles::update(vise::Host host, ToggleSet wanted, std::uint64_t now) noexcept
{
    wanted &= ~(bit(Toggle::super_jump) | bit(Toggle::freeze_time) | bit(Toggle::freeze_weather) |
                bit(Toggle::drift_mode) | bit(Toggle::nitrous) | bit(Toggle::bulletproof_tires) |
                bit(Toggle::infinite_fuel));
    if (!wanted && !applied() && !protected_vehicle.valid()) {
        requested = 0;
        rolling = false;
        return;
    }
    if (wanted == requested && now < next) {
        player.hold(NativeInvoker(host));
        if (protected_vehicle.valid())
            watch_vehicle_collision(host);
        return;
    }
    requested = wanted;
    next = now + 250;

    const NativeInvoker game(host);
    const auto current = vise::game::Player::local(game).ped_handle();
    if (!available(game, current))
        return;
    player.update(game, current, wanted);
    update_vehicle(host, current, wanted, now);
}

static bool shield(NativeInvoker game, NativeHandle car, bool on) noexcept
{
    const bool invincible = game.invoke_void(ENTITY::SET_ENTITY_INVINCIBLE, car, on);
    const bool strong = game.invoke_void(VEHICLE::SET_VEHICLE_STRONG, car, on);
    const bool visible = game.invoke_void(VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED, car, !on);
    const bool rigid = game.invoke_void(VEHICLE::_SET_VEHICLE_DEFORMATION_DISABLED, car, on);
    const bool proofs = game.invoke_void(VEHICLE::_SHIELD_VEHICLE_PROOFS, car, !on);
    return invincible && strong && visible && rigid && proofs;
}

static bool vehicle_damaged(NativeInvoker game, NativeHandle car) noexcept
{
    const auto worn = [&](std::uint64_t hash) {
        const auto health = read_float(game, hash, car);
        return health && *health < 0.995f;
    };
    return worn(VEHICLE::GET_VEHICLE_ENGINE_HEALTH) || worn(VEHICLE::GET_VEHICLE_BODY_HEALTH) ||
           worn(VEHICLE::GET_VEHICLE_PETROL_TANK_HEALTH) ||
           read_float(game, VEHICLE::_GET_VEHICLE_PERMANENT_DEFORMATION, car).value_or(0.f) > 0.f ||
           read_int(game, VEHICLE::GET_VEHICLE_NUM_OF_BROKEN_OFF_PARTS, car).value_or(0) > 0;
}

void Toggles::watch_vehicle_collision(vise::Host host) noexcept
{
    const NativeInvoker game(host);
    const auto contact = read_int(game, ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING, protected_vehicle);
    if (!contact)
        return;
    const bool touching = *contact != 0;
    repair_pending = repair_pending || (touching && !colliding);
    colliding = touching;
}

static bool rolled_over(NativeInvoker game, NativeHandle car) noexcept
{
    constexpr float tipping = 1.05f;
    const auto rotation = read_vec3(game, ENTITY::GET_ENTITY_ROTATION, car, std::int32_t{2});
    const auto speed = read_float(game, ENTITY::GET_ENTITY_SPEED, car);
    return rotation && speed && *speed < 3.f &&
           (std::abs(rotation->x) > tipping || std::abs(rotation->y) > tipping);
}

void Toggles::update_vehicle(vise::Host host, NativeHandle current, ToggleSet wanted,
                             std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    const auto god = bit(Toggle::vehicle_god_mode);
    NativeHandle car{};
    if (wanted & vehicle_toggles) {
        const auto using_now = game.try_call<NativeHandle>(PED::GET_VEHICLE_PED_IS_USING, current, false);
        if (using_now && available(game, *using_now))
            car = *using_now;
    }
    const auto target = (wanted & god) ? car : NativeHandle{};
    if (protected_vehicle != target) {
        if (protected_vehicle.valid() && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, protected_vehicle))
            shield(game, protected_vehicle, false);
        protected_vehicle = target;
        active &= ~god;
        repair_pending = target.valid();
        colliding = false;
    }
    if (!car.valid()) {
        rolling = false;
        return;
    }

    if (target.valid()) {
        watch_vehicle_collision(host);
        const bool needs_repair = repair_pending || vehicle_damaged(game, target);
        if (needs_repair) {
            const auto result = repair_vehicle(vise::game::Vehicle(game, target));
            repair_pending = result == ToolResult::unavailable || result == ToolResult::incomplete;
        }
        if (needs_repair || !(active & god) || read_int(game, ENTITY::GET_ENTITY_CAN_BE_DAMAGED, target) != 0) {
            active &= ~god;
            if (shield(game, target, true))
                active |= god;
        }
    }
    if (!(wanted & bit(Toggle::auto_flip)) || !rolled_over(game, car)) {
        rolling = false;
        return;
    }
    if (!rolling) {
        rolling = true;
        rolled_since = now;
    } else if (now - rolled_since >= 1000 && vise::game::Vehicle(game, car).set_on_ground_properly(false, 0, false)) {
        rolling = false;
    }
}

}
