#include "spot.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/player.hpp"

namespace veyron {

using namespace vise::natives;

ToolResult stand_here(vise::Host host, SavedSpot& spot) noexcept
{
    vise::NativeHandle ped;
    if (const auto result = check_player(host, ped, true); result != ToolResult::none)
        return result;
    const vise::game::NativeInvoker game(host);
    const auto position = read_vec3(game, ENTITY::GET_ENTITY_COORDS, ped, true);
    const auto heading = read_float(game, ENTITY::GET_ENTITY_HEADING, ped);
    if (!position || !heading)
        return ToolResult::unavailable;
    spot = {position->x, position->y, position->z, *heading};
    return ToolResult::none;
}

}
