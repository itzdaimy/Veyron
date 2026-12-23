#include "performer.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/movement/motion.hpp"
#include "gameplay/player/player.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

ToolResult Performer::play(vise::Host host, std::uint32_t scenario, std::uint64_t now) noexcept
{
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    const NativeInvoker game(host);
    if (!game.call<bool>(PED::IS_PED_ON_FOOT, ped))
        return ToolResult::on_foot_only;
    if (motion::in_air(game, ped) || !vise::game::Task(game).clear_ped_tasks(ped))
        return ToolResult::unavailable;
    constexpr std::int32_t endless = -1;
    if (!game.invoke_void(TASK::TASK_START_SCENARIO_IN_PLACE_HASH, ped, scenario, endless, true, std::uint32_t{0},
                          -1.f, false))
        return ToolResult::unavailable;
    performer = ped;
    started = now;
    next = now + 250;
    return ToolResult::performing;
}

ToolResult Performer::stop(vise::Host host) noexcept
{
    if (!active())
        return ToolResult::not_performing;
    const NativeInvoker game(host);
    if (available(game, performer) && game.call<bool>(PED::IS_PED_ON_FOOT, performer))
        vise::game::Task(game).clear_ped_tasks(performer);
    performer = {};
    return ToolResult::animation_stopped;
}

void Performer::update(vise::Host host, bool moved, std::uint64_t now) noexcept
{
    if (!active())
        return;
    if (moved && now - started >= moving_grace) {
        stop(host);
        return;
    }
    if (now < next)
        return;
    next = now + 250;
    NativeHandle ped;
    if (check_player(host, ped) != ToolResult::none || ped != performer ||
        !NativeInvoker(host).call<bool>(PED::IS_PED_ON_FOOT, ped))
        stop(host);
}

}
