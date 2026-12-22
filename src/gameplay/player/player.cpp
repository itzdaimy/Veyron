#include "player.hpp"
#include "gameplay/natives.hpp"

#include <vise_story.hpp>

namespace veyron {

ToolResult check_player(vise::Host host, vise::NativeHandle& ped, bool allow_mission) noexcept
{
    if (!allow_mission) {
        const auto mission = vise::story::is_mission_active(host);
        if (!mission)
            return ToolResult::unavailable;
        if (*mission)
            return ToolResult::in_mission;
    }
    const vise::game::NativeInvoker game(host);
    ped = vise::game::Player::local(game).ped_handle();
    return available(game, ped) ? ToolResult::none : ToolResult::no_player;
}

}
