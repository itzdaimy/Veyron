#include "repair.hpp"

namespace veyron {

ToolResult repair_vehicle(const vise::game::Vehicle& vehicle) noexcept
{
    if (!vehicle.repair())
        return ToolResult::unavailable;
    if (!vehicle.set_engine_health(1.f) || !vehicle.set_body_health(1.f) || !vehicle.set_petrol_tank_health(1.f))
        return ToolResult::incomplete;
    for (int wheel = 0; wheel < vise::game::Vehicle::kScriptTyreCount; ++wheel) {
        if (!vehicle.set_tyre_fixed(wheel))
            return ToolResult::incomplete;
    }
    return vehicle.engine_health() >= 0.99f && vehicle.body_health() >= 0.99f
        ? ToolResult::repaired : ToolResult::unconfirmed;
}

}
