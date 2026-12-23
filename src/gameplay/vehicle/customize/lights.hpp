#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

enum class Light : std::uint8_t {
    headlights, high_beams, hazards, left_indicator, right_indicator, siren, muted_siren
};

using LightSet = std::uint8_t;

constexpr LightSet bit(Light light) noexcept
{
    return static_cast<LightSet>(1u << static_cast<unsigned>(light));
}

class Lights {
public:
    ToolResult flip(vise::Host host, Light light, std::uint64_t now) noexcept;
    void update(vise::Host host, std::uint64_t now) noexcept;
    LightSet shown() const noexcept { return inside ? lit : LightSet{0}; }

private:
    bool turn(vise::game::NativeInvoker game, Light light, bool on) noexcept;
    bool lights_on(Light light) const noexcept { return (lit & bit(light)) != 0; }

    vise::NativeHandle car{};
    LightSet lit = 0;
    bool inside = false;
    std::uint64_t next = 0;
};

}
