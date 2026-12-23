#pragma once

#include "options.hpp"

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Autopilot {
public:
    static constexpr std::uint64_t steering_grace = 1000;
    static constexpr std::uint64_t progress_timeout = 45000;
    static constexpr int most_retries = 5;

    ToolResult start(vise::Host host, DriveOptions chosen, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, DriveOptions chosen, bool steered, std::uint64_t now) noexcept;
    void stop(vise::Host host) noexcept;
    bool active() const noexcept { return phase != Phase::idle; }

private:
    enum class Phase : std::uint8_t { idle, driving, reversing, braking };

    struct Position {
        vise::Vec3 at;
        float speed = 0;
    };

    ToolResult finish(vise::Host host, ToolResult result) noexcept;
    ToolResult follow(vise::Host host, const Position& now_at, std::uint64_t now) noexcept;
    ToolResult brake(vise::Host host, float speed, std::uint64_t now) noexcept;
    ToolResult wait_or_reverse(vise::Host host, std::uint64_t now) noexcept;
    void arrive(vise::game::NativeInvoker game, std::uint64_t now) noexcept;
    void aim(vise::game::NativeInvoker game, vise::Vec3 waypoint, vise::Vec3 from) noexcept;
    void give_task(vise::game::NativeInvoker game) noexcept;
    void set_cruise_speed(vise::game::NativeInvoker game) const noexcept;
    bool lost(float left, float speed, std::uint64_t now) noexcept;
    bool vehicle_near(vise::game::NativeInvoker game, float ahead) const noexcept;
    float distance_left(vise::Vec3 from) const noexcept;
    float cruise_speed() const noexcept;

    Phase phase = Phase::idle;
    DriveOptions options;
    vise::NativeHandle driver{};
    vise::NativeHandle car{};
    vise::Vec3 goal{};
    vise::Vec3 road{};
    bool on_route = true;
    bool slowing = false;
    int retries = 0;
    float closest = 0;
    float progress_from = 0;
    std::uint64_t wandering = 0;
    std::uint64_t checked_at = 0;
    std::uint64_t still_since = 0;
    std::uint64_t phase_until = 0;
    std::uint64_t started = 0;
    std::uint64_t next = 0;
};

}
