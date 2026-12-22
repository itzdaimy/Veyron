#pragma once

namespace veyron::run_speed {

inline constexpr int normal = 100;
inline constexpr int fastest = 300;
inline constexpr int step = 25;

constexpr bool valid(int percent) noexcept
{
    return percent >= normal && percent <= fastest && percent % step == 0;
}

}
