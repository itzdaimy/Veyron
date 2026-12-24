#pragma once

#include <cstdint>

namespace veyron {

enum class Action { none, up, down, left, right, select, back, pin };
enum class Prompts : std::uint8_t { keyboard, xbox, playstation, nintendo };

struct Sticks {
    float left_x = 0;
    float left_y = 0;
    float right_x = 0;
    float right_y = 0;
    float left_trigger = 0;
    float right_trigger = 0;
    bool left_press = false;
    bool left_bumper = false;
    bool right_bumper = false;
};

struct Gamepad {
    std::uint64_t id = 0;
    Prompts prompts = Prompts::xbox;
    int x = 0;
    int y = 0;
    bool select = false;
    bool back = false;
    bool pin = false;
    bool steering = false;
    Sticks sticks;
};

class Navigation {
public:
    Action poll(Gamepad pad, std::uint64_t now) noexcept;

private:
    Gamepad previous{};
    Action held = Action::none;
    std::uint64_t repeat_at = 0;
    bool wait_for_center = false;
};

}
