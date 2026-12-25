#pragma once

#include "gameplay/result.hpp"
#include "options.hpp"

#include <vise_game.hpp>

#include <cstdint>
#include <span>

namespace veyron {

class Recruiter {
public:
    static constexpr std::uint64_t load_timeout = 5000;
    static constexpr std::uint64_t queue_timeout = 2000;
    static constexpr std::uint64_t find_timeout = 4000;

    ToolResult start(vise::Host host, GuardKind kind, vise::Vec3 spot, float heading, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::span<const vise::NativeHandle> known, std::uint64_t now) noexcept;
    void cancel(vise::Host host) noexcept;

    bool busy() const noexcept { return phase != Phase::idle; }
    unsigned progress() const noexcept;
    vise::NativeHandle hired() const noexcept { return found; }

private:
    enum class Phase : std::uint8_t { idle, loading, queueing, finding };

    ToolResult finish(vise::Host host, ToolResult result) noexcept;
    ToolResult queue(vise::Host host, std::uint64_t now) noexcept;
    vise::NativeHandle closest(vise::game::NativeInvoker game) const noexcept;

    Phase phase = Phase::idle;
    std::uint64_t create_native = 0;
    std::uint64_t model = 0;
    vise::Vec3 position{};
    float facing = 0;
    vise::NativeHandle bystander{};
    vise::NativeHandle found{};
    std::uint64_t started = 0;
};

}
