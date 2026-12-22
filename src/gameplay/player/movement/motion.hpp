#pragma once

#include "gameplay/natives.hpp"

#include <initializer_list>

namespace veyron::motion {

inline bool any(vise::game::NativeInvoker game, vise::NativeHandle ped,
                std::initializer_list<std::uint64_t> states) noexcept
{
    for (const auto state : states) {
        if (game.call<bool>(state, ped))
            return true;
    }
    return false;
}

inline bool in_air(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept
{
    using namespace vise::natives;
    return any(game, ped, {ENTITY::IS_ENTITY_IN_AIR, PED::IS_PED_FALLING});
}

inline std::optional<vise::Vec3> velocity(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept
{
    return read_vec3(game, vise::natives::ENTITY::GET_ENTITY_SPEED_VECTOR, ped, false);
}

inline std::optional<vise::Vec3> position(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept
{
    return read_vec3(game, vise::natives::ENTITY::GET_ENTITY_COORDS, ped, true);
}

inline void set_velocity(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::Vec3 velocity) noexcept
{
    game.invoke_void(vise::natives::ENTITY::SET_ENTITY_VELOCITY, ped, velocity);
}

inline void push(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::Vec3 force, bool relative) noexcept
{
    constexpr std::int32_t steady = 1, whole_body = 0;
    game.invoke_void(vise::natives::ENTITY::APPLY_FORCE_TO_ENTITY, ped, steady, force, vise::Vec3{}, whole_body,
                     relative, true, true, false, true);
}

inline void stand_up(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept
{
    game.invoke_void(vise::natives::TASK::CLEAR_PED_TASKS_IMMEDIATELY, ped, false, false);
    set_velocity(game, ped, {});
}

inline constexpr float high_fall = 3.5f;
inline constexpr float teleport_step = 15.f;

}
