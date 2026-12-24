#include "flight.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>

namespace veyron {

static float shaped(float stick) noexcept
{
    constexpr float dead_zone = 0.18f;
    const float push = std::min(std::fabs(stick), 1.f);
    if (push <= dead_zone)
        return 0;
    const float past = (push - dead_zone) / (1 - dead_zone);
    return std::copysign(past * (0.45f + 0.55f * past * past), stick);
}

Steering FlightControls::read(const Gamepad& pad, bool (*held)(int key) noexcept) noexcept
{
    const auto axis = [&](int more, int less, float stick) {
        return std::clamp(static_cast<float>(held(more) - held(less)) + stick, -1.f, 1.f);
    };
    const auto& sticks = pad.sticks;
    Steering steering;
    steering.forward = axis('W', 'S', shaped(sticks.left_y));
    steering.right = axis('D', 'A', shaped(sticks.left_x));
    steering.up = axis(VK_SPACE, VK_CONTROL, sticks.right_trigger - sticks.left_trigger);
    steering.turn = shaped(sticks.right_x);
    steering.look_up = shaped(sticks.right_y);
    steering.zoom = axis('Z', 'X', static_cast<float>(sticks.right_bumper - sticks.left_bumper));
    steering.tilt = axis('E', 'Q', static_cast<float>(pad.x) / 32767.f);
    steering.fast = held(VK_SHIFT) || sticks.left_press;
    steering.mouse = steering.turn == 0 && steering.look_up == 0;

    const bool back = held(VK_BACK) || pad.back;
    steering.stop = back && stop_ready;
    stop_ready = stop_ready || !back;
    return steering;
}

}
