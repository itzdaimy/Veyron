#pragma once

#include "gameplay/result.hpp"

#include <array>
#include <cstdint>
#include <string_view>

#include <vise_game.hpp>

namespace veyron {

struct Weather {
    std::string_view name;
    std::uint32_t hash;
};

inline constexpr std::array<Weather, 12> weathers{{
    {"Sun", vise::game::joaat32("SUN")},
    {"Clear", vise::game::joaat32("CLEAR")},
    {"Clouds", vise::game::joaat32("CLOUDS")},
    {"Overcast", vise::game::joaat32("OVERCAST")},
    {"Drizzle", vise::game::joaat32("DRIZZLE")},
    {"Rain", vise::game::joaat32("RAIN")},
    {"Thunder", vise::game::joaat32("THUNDER")},
    {"Hurricane", vise::game::joaat32("HURRICANE")},
    {"Hail", vise::game::joaat32("HAIL")},
    {"Fog", vise::game::joaat32("FOG")},
    {"Wind", vise::game::joaat32("WIND")},
    {"Snow", vise::game::joaat32("SNOW")}
}};

class WeatherChange {
public:
    ToolResult begin(vise::Host host, int choice, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    bool pending() const noexcept { return target != 0; }
    void cancel() noexcept { target = 0; }

private:
    std::uint32_t target = 0;
    std::uint64_t deadline = 0;
};

}
