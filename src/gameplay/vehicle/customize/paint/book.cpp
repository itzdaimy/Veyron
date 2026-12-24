#include "book.hpp"
#include "gameplay/natives.hpp"

#include <algorithm>

namespace veyron {

using vise::game::NativeInvoker;
using namespace vise::natives;

std::optional<PaintColor> paint_color(NativeInvoker game, std::uint32_t part) noexcept
{
    alignas(16) std::int32_t red = 0;
    alignas(16) std::int32_t green = 0;
    alignas(16) std::int32_t blue = 0;
    if (!part || !game.call<bool>(VEHICLE::_GET_PURCHASABLE_PAINT_RGB, part, &red, &green, &blue))
        return std::nullopt;
    const auto channel = [](std::int32_t value) { return static_cast<std::uint8_t>(std::clamp(value, 0, 255)); };
    return PaintColor{channel(red), channel(green), channel(blue)};
}

void PaintBook::read_more(vise::Host host, CarParts& parts) noexcept
{
    if (ready() || broken)
        return;
    if (asked == waiting.count) {
        asked = 0;
        broken = !parts.find_paints(host, scan, waiting);
        return;
    }
    const NativeInvoker game(host);
    const auto end = std::min<std::size_t>(waiting.count, asked + paints_per_tick);
    try {
        for (; asked < end; ++asked) {
            const auto part = waiting.items[asked];
            const auto color = paint_color(game, part);
            const auto slot = color ? game.call<std::uint32_t>(VEHICLE::_GET_VEHICLE_MOD_ITEM_SLOT, part) : 0;
            if (slot)
                paints.push_back({part, slot, *color});
        }
    } catch (...) {
        broken = true;
    }
    broken = broken || (ready() && paints.empty());
}

unsigned PaintBook::progress() const noexcept
{
    return scan.total ? static_cast<unsigned>(std::uint64_t{scan.next} * 100 / scan.total) : 0;
}

const Paint* PaintBook::closest(std::uint32_t slot, PaintColor color) const noexcept
{
    const Paint* best = nullptr;
    for (const auto& paint : paints) {
        if (paint.slot == slot && (!best || color_distance(paint.color, color) < color_distance(best->color, color)))
            best = &paint;
    }
    return best;
}

}
