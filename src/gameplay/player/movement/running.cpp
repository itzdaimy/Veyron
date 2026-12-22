#include "running.hpp"
#include "motion.hpp"

#include <algorithm>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static float normal_pace(NativeInvoker game, NativeHandle ped) noexcept
{
    if (game.call<bool>(TASK::IS_PED_SPRINTING, ped))
        return 7.f;
    if (game.call<bool>(TASK::IS_PED_RUNNING, ped))
        return 4.5f;
    return game.call<bool>(TASK::IS_PED_WALKING, ped) ? 1.6f : 0.f;
}

void Running::update(NativeInvoker game, NativeHandle ped, float multiplier, float seconds) noexcept
{
    constexpr float fastest_animation = 1.15f;
    if (runner != ped) {
        stop(game);
        runner = ped;
    }
    since_push += seconds;
    game.invoke_void(PED::SET_PED_MOVE_RATE_OVERRIDE, ped, std::min(multiplier, fastest_animation));

    const auto velocity = motion::velocity(game, ped);
    if (!velocity)
        return rest();
    const float speed = std::hypot(velocity->x, velocity->y);
    if (motion::in_air(game, ped) || game.call<bool>(PED::IS_PED_JUMPING, ped)) {
        rest();
        if (since_push < 0.6f && speed > ground_speed + 0.5f) {
            const float kept = ground_speed / speed;
            motion::set_velocity(game, ped, {velocity->x * kept, velocity->y * kept, velocity->z});
        }
        return;
    }
    ground_speed = speed;
    const float pace = normal_pace(game, ped);
    const bool blocked = pace <= 0 || speed < pace / 2;
    if (blocked || motion::any(game, ped, {PED::IS_PED_RAGDOLL, PED::IS_PED_SWIMMING, PED::IS_PED_CLIMBING,
                                          PED::IS_PED_VAULTING, PED::IS_PED_DIVING, TASK::IS_PED_GETTING_UP}))
        return rest();
    push(game, *velocity, speed, pace, multiplier, seconds);
}

void Running::push(NativeInvoker game, vise::Vec3 velocity, float speed, float pace, float multiplier,
                   float seconds) noexcept
{
    constexpr float speed_per_force = 0.8f, strongest = 70.f;
    constexpr float correction_rate = 2.5f, ramp_time = 0.3f;

    const auto forward = read_vec3(game, ENTITY::GET_ENTITY_FORWARD_VECTOR, runner);
    if (!forward)
        return rest();
    const float target = pace * multiplier;
    const float expected = (target - pace) / speed_per_force;
    ground_speed = std::min(speed, target);
    correction = std::clamp(correction + correction_rate * (target - speed) * seconds / speed_per_force,
                            -expected, strongest);
    ramp = std::min(1.f, ramp + seconds / ramp_time);
    const float force = std::clamp((expected + correction) * ramp, 0.f, strongest);
    if (force <= 0)
        return;
    const float sideways = (velocity.x * forward->y - velocity.y * forward->x) / speed;
    const float ahead = (velocity.x * forward->x + velocity.y * forward->y) / speed;
    motion::push(game, runner, {sideways * force, ahead * force, 0}, true);
    since_push = 0;
}

void Running::stop(NativeInvoker game) noexcept
{
    if (runner.valid() && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, runner))
        game.invoke_void(PED::_CLEAR_PED_MOVE_RATE_OVERRIDE, runner);
    *this = {};
}

}
