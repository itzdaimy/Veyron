#include "reveal.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"

#include <chrono>
#include <cstdio>

namespace veyron {

using vise::game::NativeInvoker;
using vise::Vec3;
using namespace vise::natives;

static constexpr std::uint32_t fog_map = 0x36548962;
static constexpr float west = -10500.f;
static constexpr float south = -8700.f;
static constexpr float spacing = 25.f;
static constexpr int columns = 573;
static constexpr int points = columns * 733;
static constexpr int batch = 64;
static constexpr std::chrono::milliseconds time_per_tick{4};

static Vec3 point(int index) noexcept
{
    return {west + static_cast<float>(index % columns) * spacing, south + static_cast<float>(index / columns) * spacing,
            0};
}

ToolResult MapReveal::start(vise::Host host, std::uint64_t now) noexcept
{
    if (active)
        return ToolResult::revealing_map;
    vise::NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    active = true;
    next = 0;
    started = now;
    return ToolResult::revealing_map;
}

ToolResult MapReveal::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!active)
        return ToolResult::none;
    const NativeInvoker game(host);
    const auto until = std::chrono::steady_clock::now() + time_per_tick;
    while (next < points) {
        for (int i = 0; i < batch && next < points; ++i, ++next) {
            if (!game.invoke_void(MAP::SET_MINIMAP_FOW_REVEAL_COORDINATE, point(next), fog_map)) {
                active = false;
                return ToolResult::unavailable;
            }
        }
        if (std::chrono::steady_clock::now() >= until)
            return ToolResult::revealing_map;
    }
    active = false;
    if (!game.invoke_void(MAP::_SET_MINIMAP_FOW_SHOULD_UPDATE, true, fog_map))
        return ToolResult::unavailable;
    report(host, now);
    return ToolResult::map_revealed;
}

unsigned MapReveal::progress() const noexcept
{
    return static_cast<unsigned>(next / (points / 100));
}

void MapReveal::report(vise::Host host, std::uint64_t now) const noexcept
{
    constexpr int samples = 100;
    const NativeInvoker game(host);
    int clear = 0;
    for (int i = 0; i < samples; ++i)
        clear += game.call<bool>(MAP::_IS_LOCATION_REVEALED_IN_FOW_AREA, point(i * (points / samples)), fog_map);
    char text[96];
    std::snprintf(text, sizeof(text), "Veyron: map reveal took %llu ms, %d of %d samples are clear", now - started,
                  clear, samples);
    host.log(VISE_LOG_INFO, text);
}

}
