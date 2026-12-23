#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Performer {
public:
    static constexpr std::uint64_t moving_grace = 1000;

    ToolResult play(vise::Host host, std::uint32_t scenario, std::uint64_t now) noexcept;
    ToolResult stop(vise::Host host) noexcept;
    void update(vise::Host host, bool moved, std::uint64_t now) noexcept;
    bool active() const noexcept { return performer.valid(); }

private:
    vise::NativeHandle performer{};
    std::uint64_t started = 0;
    std::uint64_t next = 0;
};

}
