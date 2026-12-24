#pragma once

#include "gameplay/result.hpp"

#include <vise.hpp>

#include <cstdint>

namespace veyron {

class MapReveal {
public:
    ToolResult start(vise::Host host, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    bool running() const noexcept { return active; }
    unsigned progress() const noexcept;

private:
    void report(vise::Host host, std::uint64_t now) const noexcept;

    bool active = false;
    int next = 0;
    std::uint64_t started = 0;
};

}
