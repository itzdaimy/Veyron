#include "input/flight.hpp"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <set>

using namespace veyron;

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

static std::set<int> keys;

static bool held(int key) noexcept
{
    return keys.contains(key);
}

int main()
{
    FlightControls controls;
    Gamepad pad;
    keys = {VK_BACK};
    CHECK(!controls.read(pad, held).stop && !controls.read(pad, held).stop);
    keys = {'W', 'A', VK_SPACE, VK_SHIFT, 'Z', 'Q'};
    auto steering = controls.read(pad, held);
    CHECK(steering.forward == 1 && steering.right == -1 && steering.up == 1 && steering.fast);
    CHECK(steering.zoom == 1 && steering.tilt == -1 && steering.mouse && !steering.stop);
    keys = {'W', 'S', VK_BACK};
    steering = controls.read(pad, held);
    CHECK(steering.stop && !steering.forward);

    keys.clear();
    pad.sticks = {.left_x = 0.1f, .left_y = 1, .right_x = -0.5f, .left_trigger = 1, .left_press = true,
                  .left_bumper = true};
    pad.x = 32767;
    steering = controls.read(pad, held);
    CHECK(!steering.right && steering.forward == 1 && steering.turn < -0.1f && steering.turn > -0.5f);
    CHECK(!steering.mouse && steering.up == -1 && steering.fast && steering.zoom == -1 && steering.tilt == 1);
    pad.back = true;
    CHECK(controls.read(pad, held).stop);
    controls.reset();
    CHECK(!controls.read(pad, held).stop);
}
