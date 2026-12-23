#pragma once

#include "game/plate/plates.hpp"
#include "gameplay/result.hpp"

#include <vise.hpp>

#include <cstdint>

namespace veyron {

ToolResult plate_problem(vise::Host host, Plates& plates) noexcept;
ToolResult set_plate(vise::Host host, Plates& plates, const PlateText& text) noexcept;

class PlateFitter {
public:
    static constexpr std::uint64_t check_interval = 100;
    static constexpr std::uint64_t watch_time = 2000;

    void begin(vise::NativeHandle spawned, const PlateText& wanted, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, Plates& plates, std::uint64_t now) noexcept;
    bool active() const noexcept { return car.valid(); }

private:
    vise::NativeHandle car{};
    PlateText text;
    std::uint64_t next = 0;
    std::uint64_t deadline = 0;
};

}
