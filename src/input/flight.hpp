#pragma once

#include "navigation.hpp"

namespace veyron {

struct Steering {
    float forward = 0;
    float right = 0;
    float up = 0;
    float turn = 0;
    float look_up = 0;
    float zoom = 0;
    float tilt = 0;
    bool fast = false;
    bool mouse = false;
    bool stop = false;
};

class FlightControls {
public:
    Steering read(const Gamepad& pad, bool (*held)(int key) noexcept) noexcept;
    void reset() noexcept { stop_ready = false; }

private:
    bool stop_ready = false;
};

}
