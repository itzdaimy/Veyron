#include "super_jump.hpp"
#include "motion.hpp"

#include <algorithm>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using vise::Vec3;
using namespace vise::natives;

static constexpr float gravity = 9.81f;
static constexpr float jump_height = 8.f;
static const float launch_speed = std::sqrt(2 * gravity * jump_height);

void SuperJump::update(NativeInvoker game, NativeHandle ped, float seconds) noexcept
{
    if (phase == Phase::ready &&
        (!game.call<bool>(PED::IS_PED_JUMPING, ped) ||
         motion::any(game, ped, {PED::IS_PED_SWIMMING, PED::IS_PED_CLIMBING, PED::IS_PED_RAGDOLL})))
        return;
    const auto at = motion::position(game, ped);
    const auto velocity = motion::velocity(game, ped);
    if (!at || !velocity)
        return stop();
    if (phase == Phase::ready)
        begin(*at);
    if (std::hypot(at->x - last_position.x, at->y - last_position.y, at->z - last_position.z) > motion::teleport_step)
        return stop();

    const bool airborne = motion::in_air(game, ped);
    if (phase == Phase::takeoff) {
        if (airborne)
            lift(game, ped, *velocity, seconds);
        else if (!game.call<bool>(PED::IS_PED_JUMPING, ped))
            return stop();
    } else if (phase == Phase::flight && airborne) {
        fly(game, ped, *at, *velocity, seconds);
    } else if (!airborne) {
        land(game, ped, *at, seconds);
    }
    last_position = *at;
}

void SuperJump::begin(Vec3 at) noexcept
{
    *this = {};
    phase = Phase::takeoff;
    last_position = at;
    highest = at.z;
}

void SuperJump::lift(NativeInvoker game, NativeHandle ped, Vec3 velocity, float seconds) noexcept
{
    constexpr float lift_time = 0.12f;
    elapsed += seconds;
    if (velocity.z < launch_speed)
        motion::set_velocity(game, ped, {velocity.x, velocity.y, launch_speed});
    if (std::hypot(velocity.x, velocity.y) > std::hypot(course.x, course.y))
        course = {velocity.x, velocity.y, 0};
    if (elapsed < lift_time)
        return;
    phase = Phase::flight;
    moving = std::hypot(course.x, course.y) > 0.5f;
    last_velocity = velocity;
    elapsed = 0;
}

void SuperJump::fly(NativeInvoker game, NativeHandle ped, Vec3 at, Vec3 velocity, float seconds) noexcept
{
    constexpr float strongest = 20.f, response = 0.8f, rise_rate = 2.f, course_rate = 4.f;
    static const float flight_time = 2 * launch_speed / gravity;

    elapsed += seconds;
    highest = std::max(highest, at.z);
    if (elapsed > flight_time)
        return;
    if (moving) {
        const float wanted = std::hypot(course.x, course.y) * seconds;
        const float moved = std::hypot(at.x - last_position.x, at.y - last_position.y);
        blocked = wanted > 0.02f && moved < wanted / 3 ? blocked + 1 : 0;
        moving = blocked < 6;
    }
    const auto limit = [=](float force) { return std::clamp(force, -strongest, strongest); };
    const auto steer = [&](float missing, float rate, float& total) {
        total = limit(total + missing * seconds);
        return limit(response * missing + rate * total);
    };
    Vec3 force{};
    if (moving) {
        force.x = steer(course.x - (velocity.x + last_velocity.x) / 2, course_rate, correction.x);
        force.y = steer(course.y - (velocity.y + last_velocity.y) / 2, course_rate, correction.y);
    }
    const float climb = launch_speed - gravity * elapsed;
    force.z = steer(climb - (velocity.z + last_velocity.z) / 2, rise_rate, correction.z);
    last_velocity = velocity;
    motion::push(game, ped, force, false);
}

void SuperJump::land(NativeInvoker game, NativeHandle ped, Vec3 at, float seconds) noexcept
{
    constexpr float safe_time = 1.f;
    if (phase == Phase::flight) {
        phase = Phase::landed;
        elapsed = 0;
        if (highest - at.z >= motion::high_fall)
            motion::stand_up(game, ped);
    }
    const bool jumping = game.call<bool>(PED::IS_PED_JUMPING, ped);
    if (jumping && rested)
        return begin(at);
    rested = rested || !jumping;
    elapsed += seconds;
    if (elapsed >= safe_time)
        stop();
}

}
