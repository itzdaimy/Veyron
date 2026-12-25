#include "recruiter.hpp"

#include <algorithm>

namespace veyron {

using vise::NativeHandle;
using vise::game::NativeInvoker;
using namespace vise::natives;

static constexpr std::array<std::uint64_t, guard_kind_names.size()> models{
    0x338C29CB996D7D58, 0x1DB6838691F188B1, 0x0CF7D6E42B585A9F, 0xF63449A8E51DB6A3,
    0x3A978560BD62CDE3, 0xEE7356B24682FB94, 0x47552309E06E00EB, 0x93DC85E366C863A5
};

unsigned Recruiter::progress() const noexcept
{
    switch (phase) {
    case Phase::loading: return 25;
    case Phase::queueing: return 50;
    case Phase::finding: return 75;
    default: return 0;
    }
}

ToolResult Recruiter::start(vise::Host host, GuardKind kind, vise::Vec3 spot, float heading, std::uint64_t now) noexcept
{
    if (busy())
        return ToolResult::hiring;
    if (!create_native && host.resolve_native_name("VISE::_CREATE_PED", &create_native) != VISE_OK)
        create_native = 0;
    if (!create_native)
        return ToolResult::needs_newer_vise;
    model = models[static_cast<std::size_t>(kind)];
    if (!NativeInvoker(host).invoke_void(STREAMING::REQUEST_MODEL, model))
        return ToolResult::unavailable;
    position = spot;
    facing = heading;
    bystander = found = {};
    phase = Phase::loading;
    started = now;
    return ToolResult::hiring;
}

ToolResult Recruiter::update(vise::Host host, std::span<const NativeHandle> known, std::uint64_t now) noexcept
{
    const NativeInvoker game(host);
    switch (phase) {
    case Phase::idle:
        return ToolResult::none;
    case Phase::loading: {
        const auto loaded = game.try_call<bool>(STREAMING::HAS_MODEL_LOADED, model);
        if (!loaded)
            return finish(host, ToolResult::unavailable);
        if (!*loaded)
            return now - started >= load_timeout ? finish(host, ToolResult::model_timeout) : ToolResult::none;
        bystander = closest(game);
        phase = Phase::queueing;
        started = now;
        return queue(host, now);
    }
    case Phase::queueing:
        return queue(host, now);
    case Phase::finding: {
        const auto ped = closest(game);
        if (ped.valid() && ped != bystander && std::find(known.begin(), known.end(), ped) == known.end()) {
            found = ped;
            return finish(host, ToolResult::guard_hired);
        }
        return now - started >= find_timeout ? finish(host, ToolResult::guard_missing) : ToolResult::none;
    }
    }
    return ToolResult::none;
}

ToolResult Recruiter::queue(vise::Host host, std::uint64_t now) noexcept
{
    vise::NativeCall call;
    call.push_u64(model);
    call.push_vec3(position);
    call.push_f32(facing);
    if (!NativeInvoker(host).call_raw(create_native, call) || !call.ctx.return_count)
        return finish(host, ToolResult::guard_missing);
    if (call.return_i32() == 1) {
        phase = Phase::finding;
        started = now;
        return ToolResult::none;
    }
    return now - started >= queue_timeout ? finish(host, ToolResult::guard_missing) : ToolResult::none;
}

NativeHandle Recruiter::closest(NativeInvoker game) const noexcept
{
    constexpr float search_radius = 4.f;
    alignas(16) NativeHandle ped{};
    if (!game.call<bool>(PED::GET_CLOSEST_PED, position, search_radius, true, true, &ped, false, false, false, false) ||
        !ped.valid())
        return {};
    return vise::game::Entity(game, ped).model_hash() == model ? ped : NativeHandle{};
}

ToolResult Recruiter::finish(vise::Host host, ToolResult result) noexcept
{
    NativeInvoker(host).invoke_void(STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED, model);
    phase = Phase::idle;
    return result;
}

void Recruiter::cancel(vise::Host host) noexcept
{
    if (busy())
        finish(host, ToolResult::none);
}

}
