#pragma once

#include <cstdint>

#include <vise.hpp>
#include "law/heat.hpp"

namespace veyron {

enum class Tool : std::uint8_t { none, repair, clear_wanted, set_time };

enum class ToolResult : std::uint8_t {
    none, repaired, cleared, time_set, no_vehicle, no_wanted, in_mission,
    no_player, unavailable, incomplete, unconfirmed, checking, heat_unavailable, stars_only, timed_out
};

class Gameplay {
public:
    ToolResult run(vise::Host host, Tool tool, int hour, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    bool pending() const noexcept { return player.valid(); }
    unsigned progress() const noexcept { return heat.progress(); }
    void cancel() noexcept
    {
        player = {};
        heat.cancel();
    }

private:
    ToolResult check_wanted(vise::Host host, std::uint64_t now) noexcept;
    ToolResult clear_wanted(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    vise::NativeHandle player{};
    HeatSearch heat;
    std::uint64_t started = 0;
    std::uint64_t check_at = 0;
    bool had_stars = false;
    bool retried = false;
};

}
