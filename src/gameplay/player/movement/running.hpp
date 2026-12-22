#pragma once

#include <vise_game.hpp>

namespace veyron {

class Running {
public:
    void update(vise::game::NativeInvoker game, vise::NativeHandle ped, float multiplier, float seconds) noexcept;
    void stop(vise::game::NativeInvoker game) noexcept;
    bool active() const noexcept { return runner.valid(); }

private:
    void push(vise::game::NativeInvoker game, vise::Vec3 velocity, float speed, float pace, float multiplier,
              float seconds) noexcept;
    void rest() noexcept { correction = ramp = 0; }

    vise::NativeHandle runner{};
    float correction = 0;
    float ramp = 0;
    float ground_speed = 0;
    float since_push = 99;
};

}
