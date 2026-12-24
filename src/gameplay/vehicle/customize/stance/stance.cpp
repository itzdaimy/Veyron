#include "stance.hpp"
#include "gameplay/natives.hpp"

#include <cmath>

namespace veyron {

using vise::NativeHandle;
using Access = Wheels::Access;

static constexpr float same_height = 1e-3f;
static constexpr float same_tilt = 1e-3f;
static constexpr float unchanged = 1e-5f;

static bool alike(const WheelTilt& a, const WheelTilt& b, float tolerance) noexcept
{
    for (std::size_t i = 0; i < a.rows.size(); ++i) {
        if (std::fabs(a.rows[i] - b.rows[i]) > tolerance)
            return false;
    }
    return true;
}

static bool alike(const Wheel& a, const Wheel& b) noexcept
{
    return std::fabs(a.height - b.height) <= unchanged && std::fabs(a.sideways - b.sideways) <= unchanged &&
           alike(a.tilt, b.tilt, unchanged);
}

static bool same_wheel(const Wheel& a, const Wheel& b) noexcept
{
    return a.address == b.address && a.suspension == b.suspension && a.place == b.place;
}

static bool expected(const Wheel& found, const Wheel& stock, const Wheel& applied) noexcept
{
    const bool height = std::fabs(found.height - applied.height) <= same_height ||
                        std::fabs(found.height - stock.height) <= same_height;
    return height && (alike(found.tilt, applied.tilt, same_tilt) || alike(found.tilt, stock.tilt, same_tilt));
}

static WheelTilt tilted(const WheelTilt& stock, float degrees) noexcept
{
    constexpr float radians = 3.14159265f / 180;
    const float cosine = std::cos(degrees * radians);
    const float sine = std::sin(degrees * radians);
    auto tilt = stock;
    for (std::size_t row = 0; row < tilt.rows.size(); row += 4) {
        const float x = stock.rows[row];
        const float z = stock.rows[row + 2];
        tilt.rows[row] = cosine * x + sine * z;
        tilt.rows[row + 2] = cosine * z - sine * x;
    }
    return tilt;
}

static Wheel posed(const Wheel& stock, std::size_t index, const Stance& stance) noexcept
{
    const bool front = is_front(index);
    const float side = is_left(index) ? -1.f : 1.f;
    const float height = front ? stance.front_height : stance.rear_height;
    const float width = front ? stance.front_width : stance.rear_width;
    const float camber = front ? stance.front_camber : stance.rear_camber;
    auto wheel = stock;
    wheel.height = std::clamp(stock.height + height / 1000, -1.f, 1.f);
    wheel.sideways = stock.sideways + side * width / 2000;
    if (camber != 0)
        wheel.tilt = tilted(stock.tilt, side * camber);
    return wheel;
}

static ToolResult explain(Access access) noexcept
{
    switch (access) {
    case Access::done: return ToolResult::none;
    case Access::not_four: return ToolResult::needs_four_wheels;
    case Access::already_lowered: return ToolResult::stance_lowered;
    case Access::fault: return ToolResult::stance_off;
    default: return ToolResult::stance_refused;
    }
}

ToolResult StanceKeeper::problem(vise::Host host) noexcept
{
    switch (wheels.state(host)) {
    case Wheels::State::ready: return ToolResult::none;
    case Wheels::State::faulted: return ToolResult::stance_off;
    default: return ToolResult::needs_known_build;
    }
}

ToolResult StanceKeeper::apply(vise::Host host, const Stance& wanted) noexcept
{
    FourWheels found;
    if (const auto result = explain(wheels.read(host, owner, found)); result != ToolResult::none)
        return result;
    for (std::size_t i = 0; i < found.size(); ++i) {
        if (!same_wheel(found[i], stock[i]) || !expected(found[i], stock[i], applied[i]))
            return ToolResult::stance_refused;
    }
    for (std::size_t i = 0; i < found.size(); ++i) {
        const auto target = posed(stock[i], i, wanted);
        if (!alike(found[i], target)) {
            if (const auto result = explain(wheels.write(host, target)); result != ToolResult::none)
                return result;
        }
        applied[i] = target;
    }
    current = wanted;
    return ToolResult::none;
}

void StanceKeeper::let_go(vise::Host host) noexcept
{
    if (owner.valid() && vise::game::NativeInvoker(host).call<bool>(vise::natives::ENTITY::DOES_ENTITY_EXIST, owner))
        apply(host, {});
    owner = {};
    current = {};
}

ToolResult StanceKeeper::set(vise::Host host, NativeHandle car, const Stance& wanted, std::uint64_t now) noexcept
{
    if (const auto result = problem(host); result != ToolResult::none)
        return result;
    if (car != owner) {
        FourWheels found;
        if (const auto result = explain(wheels.read(host, car, found)); result != ToolResult::none)
            return result;
        if (wanted == Stance{})
            return ToolResult::none;
        let_go(host);
        owner = car;
        stock = applied = found;
    }
    next = now + check_interval;
    return apply(host, within_limits(wanted));
}

void StanceKeeper::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!owner.valid() || now < next)
        return;
    next = now + check_interval;
    if (!vise::game::NativeInvoker(host).call<bool>(vise::natives::ENTITY::DOES_ENTITY_EXIST, owner)) {
        owner = {};
        current = {};
        return;
    }
    if (current != Stance{})
        apply(host, current);
}

}
