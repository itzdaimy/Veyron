#pragma once

#include <cstdint>

namespace veyron {

enum class Tool : std::uint8_t { none, repair, clear_wanted, set_time, waypoint, location, undo_teleport };

enum class ToolResult : std::uint8_t {
    none, repaired, cleared, time_set, no_vehicle, no_wanted, in_mission,
    no_player, unavailable, incomplete, unconfirmed, checking, heat_unavailable, stars_only, timed_out,
    teleported, no_waypoint, no_ground, no_undo
};

}
