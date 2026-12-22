#include "weather.hpp"

namespace veyron {

ToolResult WeatherChange::begin(vise::Host host, int choice, std::uint64_t now) noexcept
{
    constexpr float fade_seconds = 2.f;
    if (choice < 0 || choice >= static_cast<int>(weathers.size()))
        return ToolResult::unavailable;
    const vise::game::World world(host);
    const auto hash = weathers[choice].hash;
    const bool sent = world.is_weather_frozen()
        ? world.set_curr_weather_state(hash, hash, 0.f, true)
        : world.set_weather_type(hash, false, false, true, fade_seconds);
    if (!sent)
        return ToolResult::unavailable;
    target = hash;
    deadline = now + 1000;
    return ToolResult::checking;
}

ToolResult WeatherChange::update(vise::Host host, std::uint64_t now) noexcept
{
    const auto state = vise::game::World(host).weather_state();
    const bool arrived = state && (state->prev_hash == target || state->next_hash == target);
    if (!arrived && now < deadline)
        return ToolResult::checking;
    cancel();
    return arrived ? ToolResult::weather_set : ToolResult::weather_refused;
}

}
