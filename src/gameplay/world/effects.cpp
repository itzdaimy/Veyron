#include "effects.hpp"
#include "gameplay/natives.hpp"

#include <vise_story.hpp>

namespace veyron {

using vise::game::Population;
using vise::game::World;

static constexpr ToggleSet freezes = bit(Toggle::freeze_time) | bit(Toggle::freeze_weather);

void WorldEffects::update(vise::Host host, WorldOptions wanted, ToggleSet toggles, std::uint64_t now) noexcept
{
    toggles &= freezes;
    const bool idle = applied == WorldOptions{} && !frozen && !cap_raised;
    if (wanted == WorldOptions{} && !toggles && idle) {
        requested = wanted;
        requested_toggles = 0;
        return;
    }
    const vise::game::NativeInvoker game(host);
    const Population population(game);
    if (wanted != requested || toggles != requested_toggles || now >= next) {
        requested = wanted;
        requested_toggles = toggles;
        next = now + 250;
        if (available(game, vise::game::Player::local(game).ped_handle())) {
            if (vise::story::is_mission_active(host).value_or(true)) {
                wanted = {};
                toggles = 0;
            }
            const World world(game);
            freeze(world, toggles);
            change_wind(world, wanted.wind);
            change_speed(world, wanted.speed);
            applied.traffic = wanted.traffic;
            applied.people = wanted.people;
            raise_traffic_cap(population);
        } else if (wanted.speed > applied.speed) {
            change_speed(World(game), wanted.speed);
        }
    }
    hold_density(population);
}

void WorldEffects::freeze(World world, ToggleSet toggles) noexcept
{
    const auto apply = [&](Toggle toggle, auto set) {
        const auto flag = bit(toggle);
        const bool on = (toggles & flag) != 0;
        if ((on || (frozen & flag)) && set(on))
            frozen = on ? frozen | flag : frozen & ~flag;
    };
    apply(Toggle::freeze_time, [&](bool on) { return world.pause_clock(on); });
    apply(Toggle::freeze_weather, [&](bool on) { return world.set_weather_frozen(on); });
}

void WorldEffects::change_wind(World world, std::uint8_t wind) noexcept
{
    constexpr float natural = -1.f;
    if ((wind || applied.wind) && world.set_wind_speed(wind ? wind : natural))
        applied.wind = wind;
}

void WorldEffects::change_speed(World world, std::uint8_t speed) noexcept
{
    if (speed == 100 && applied.speed == 100)
        return;
    const float scale = speed / 100.f;
    if (std::abs(world.script_time_scale() - scale) < 0.005f || world.set_time_scale(scale))
        applied.speed = speed;
}

void WorldEffects::raise_traffic_cap(Population population) noexcept
{
    const bool busy = applied.traffic > 100;
    if ((busy || cap_raised) && population.set_vehicle_density_cap(busy ? applied.traffic / 100.f : 1.f))
        cap_raised = busy;
}

void WorldEffects::hold_density(Population population) const noexcept
{
    if (applied.traffic != 100) {
        const float traffic = applied.traffic / 100.f;
        population.set_vehicle_density_this_frame(traffic);
        population.set_vehicle_density_on_roads_this_frame(traffic);
    }
    if (applied.people != 100) {
        const float people = applied.people / 100.f;
        population.set_ped_density_this_frame(people);
        if (people < 1.f) {
            population.set_scenario_ped_density_this_frame(people);
            population.set_wandering_ped_density_this_frame(people);
        }
    }
}

}
