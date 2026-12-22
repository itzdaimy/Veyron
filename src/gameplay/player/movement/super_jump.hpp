#pragma once

#include <vise_game.hpp>

namespace veyron {

class SuperJump {
public:
    void update(vise::game::NativeInvoker game, vise::NativeHandle ped, float seconds) noexcept;
    void stop() noexcept { *this = {}; }
    bool active() const noexcept { return phase != Phase::ready; }

private:
    enum class Phase : std::uint8_t { ready, takeoff, flight, landed };

    void begin(vise::Vec3 at) noexcept;
    void lift(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::Vec3 velocity, float seconds) noexcept;
    void fly(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::Vec3 at, vise::Vec3 velocity,
             float seconds) noexcept;
    void land(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::Vec3 at, float seconds) noexcept;

    Phase phase = Phase::ready;
    float elapsed = 0;
    float highest = 0;
    bool moving = false;
    bool rested = false;
    int blocked = 0;
    vise::Vec3 last_position{};
    vise::Vec3 last_velocity{};
    vise::Vec3 course{};
    vise::Vec3 correction{};
};

}
