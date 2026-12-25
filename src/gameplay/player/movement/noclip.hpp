#pragma once

#include "gameplay/camera/flight.hpp"
#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Noclip {
public:
    ToolResult start(vise::Host host) noexcept;
    ToolResult update(vise::Host host, CameraSpeed speed, const Steering& steering, float seconds,
                      std::uint64_t now) noexcept;
    ToolResult stop(vise::Host host, std::uint64_t now) noexcept;
    void land(vise::Host host, std::uint64_t now) noexcept;
    bool active() const noexcept { return held.valid(); }
    bool safe() const noexcept { return active() || falling.valid(); }

private:
    ToolResult interruption(vise::Host host) const noexcept;
    void unprotect(vise::game::NativeInvoker game) noexcept;
    void leave_floor(vise::game::NativeInvoker game) const noexcept;

    Flight flight;
    vise::NativeHandle pilot{};
    vise::NativeHandle held{};
    vise::NativeHandle falling{};
    float heading = 0;
    std::uint64_t released = 0;
    std::uint64_t airborne_at = 0;
};

}
