#include "lights.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/current.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::uint32_t indicator_groups[] = {0xE91D4563, 0xF9C8D7FC};

static bool set_headlights(NativeInvoker game, NativeHandle car, bool on) noexcept
{
    constexpr std::int32_t off_mode = 1;
    constexpr std::int32_t on_mode = 2;
    return game.invoke_void(VEHICLE::SET_VEHICLE_LIGHTS, car, on ? on_mode : off_mode);
}

static bool set_indicator(NativeInvoker game, NativeHandle car, bool left, bool on) noexcept
{
    return game.invoke_void(VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS, car, std::int32_t{left}, on);
}

static bool set_hazards(NativeInvoker game, NativeHandle car, bool on) noexcept
{
    bool done = game.invoke_void(VEHICLE::_SET_VEHICLE_ALL_LIGHTS_ON, car, on);
    for (const bool left : {false, true})
        done = set_indicator(game, car, left, on) && done;
    for (const auto group : indicator_groups) {
        done = game.invoke_void(VEHICLE::_SET_LIGHTS_STATE, car, group, on, 0, 0) && done;
        if (!on)
            done = game.invoke_void(VEHICLE::_SET_LIGHTS_TO_CONTROL_INPUT_STATE, car, group, false, 0, 0) && done;
    }
    return done;
}

bool Lights::turn(NativeInvoker game, Light light, bool on) noexcept
{
    bool done = false;
    switch (light) {
    case Light::headlights:
        if (!on && lights_on(Light::high_beams) && !turn(game, Light::high_beams, false))
            return false;
        done = set_headlights(game, car, on);
        break;
    case Light::high_beams:
        if (on && !turn(game, Light::headlights, true))
            return false;
        done = game.invoke_void(VEHICLE::SET_VEHICLE_FULLBEAM, car, on);
        break;
    case Light::hazards:
        done = set_hazards(game, car, on);
        lit &= ~(bit(Light::left_indicator) | bit(Light::right_indicator));
        break;
    case Light::left_indicator:
    case Light::right_indicator: {
        const auto other = light == Light::left_indicator ? Light::right_indicator : Light::left_indicator;
        if (on && lights_on(Light::hazards) && !turn(game, Light::hazards, false))
            return false;
        if (on && lights_on(other) && !turn(game, other, false))
            return false;
        done = set_indicator(game, car, light == Light::left_indicator, on);
        break;
    }
    case Light::siren:
        done = game.invoke_void(VEHICLE::SET_VEHICLE_SIREN, car, on);
        break;
    case Light::muted_siren:
        done = game.invoke_void(VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS, car, on);
        break;
    }
    if (done)
        lit = static_cast<LightSet>(on ? lit | bit(light) : lit & ~bit(light));
    return done;
}

ToolResult Lights::flip(vise::Host host, Light light, std::uint64_t now) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    NativeHandle current;
    if (const auto result = current_vehicle(game, ped, current); result != ToolResult::none)
        return result;
    if (current != car) {
        car = current;
        lit = 0;
    }
    inside = true;
    next = now + 500;
    return turn(game, light, !lights_on(light)) ? ToolResult::none : ToolResult::unavailable;
}

void Lights::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!lit || now < next)
        return;
    next = now + 500;
    const NativeInvoker game(host);
    const auto ped = vise::game::Player::local(game).ped_handle();
    NativeHandle current{};
    inside = available(game, ped) && current_vehicle(game, ped, current) == ToolResult::none && current == car;
    if (inside && lights_on(Light::hazards))
        set_hazards(game, car, true);
}

}
