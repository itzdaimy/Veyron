#include "painter.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/vehicle/customize/workshop/fitter.hpp"

#include <algorithm>

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;

static bool holds(const HashList& slots, std::uint32_t slot) noexcept
{
    const auto known = slots.view();
    return std::find(known.begin(), known.end(), slot) != known.end();
}

static std::uint32_t slot_of(PaintLayer layer, const HashList& slots) noexcept
{
    switch (layer) {
    case PaintLayer::primary: return primary_slot;
    case PaintLayer::third: return third_slot;
    default: break;
    }
    return !holds(slots, secondary_slot) && holds(slots, other_secondary_slot) ? other_secondary_slot : secondary_slot;
}

CarColors Painter::read(vise::Host host, CarParts& parts, NativeHandle target) noexcept
{
    CarColors found;
    HashList slots;
    if (!parts.slots(host, target, slots))
        return found;
    const NativeInvoker game(host);
    found.has_third = holds(slots, third_slot);
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        const auto part = parts.fitted(host, target, slot_of(static_cast<PaintLayer>(i), slots));
        if (const auto color = paint_color(game, part.value_or(0))) {
            found.colors[i] = *color;
            found.known[i] = true;
        }
    }
    return found;
}

void Painter::paint(NativeHandle target, PaintLayer layer, PaintColor color) noexcept
{
    if (target != car)
        jobs = {};
    car = target;
    jobs[static_cast<std::size_t>(layer)].wanted = color;
}

void Painter::stop() noexcept
{
    jobs = {};
}

bool Painter::waiting() const noexcept
{
    return std::any_of(jobs.begin(), jobs.end(), [](const Job& job) { return job.wanted.has_value(); });
}

ToolResult Painter::apply(vise::Host host, CarParts& parts, Originals& originals, PaintLayer layer,
                          std::uint64_t now) noexcept
{
    auto& job = jobs[static_cast<std::size_t>(layer)];
    const auto color = *job.wanted;
    job.wanted.reset();
    HashList slots;
    if (!parts.slots(host, car, slots))
        return ToolResult::unavailable;
    if (layer == PaintLayer::third && !holds(slots, third_slot))
        return ToolResult::no_third_color;
    const auto slot = slot_of(layer, slots);
    const auto* paint = book.closest(slot, color);
    const auto current = parts.fitted(host, car, slot);
    if (!paint || !current)
        return ToolResult::paint_refused;
    originals.remember(car, {slot, *current});
    if (!job.check_at)
        job.before = *current;
    job.slot = slot;
    job.part = paint->part;
    job.next = now + change_interval;
    job.check_at = now + settle_time;
    if (*current != paint->part)
        swap_part(host, car, *current, paint->part);
    return ToolResult::none;
}

ToolResult Painter::check(vise::Host host, CarParts& parts, Job& job) noexcept
{
    job.check_at = 0;
    const auto current = parts.fitted(host, car, job.slot);
    if (!current || *current == job.part)
        return ToolResult::none;
    swap_part(host, car, *current, job.before);
    return ToolResult::paint_refused;
}

ToolResult Painter::update(vise::Host host, CarParts& parts, Originals& originals, std::uint64_t now) noexcept
{
    const bool changing = waiting();
    const bool checking = std::any_of(jobs.begin(), jobs.end(), [](const Job& job) { return job.check_at != 0; });
    if (!changing && !checking)
        return ToolResult::none;
    if (!NativeInvoker(host).call<bool>(vise::natives::ENTITY::DOES_ENTITY_EXIST, car)) {
        stop();
        return ToolResult::none;
    }
    if (changing && !book.ready()) {
        book.read_more(host, parts);
        if (!book.failed())
            return ToolResult::none;
        stop();
        return ToolResult::paints_unreadable;
    }
    auto result = ToolResult::none;
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        auto& job = jobs[i];
        auto outcome = ToolResult::none;
        if (job.wanted && now >= job.next)
            outcome = apply(host, parts, originals, static_cast<PaintLayer>(i), now);
        else if (!job.wanted && job.check_at && now >= job.check_at)
            outcome = check(host, parts, job);
        if (outcome != ToolResult::none)
            result = outcome;
    }
    return result;
}

}
