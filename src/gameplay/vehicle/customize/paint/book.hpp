#pragma once

#include "colors.hpp"
#include "game/parts/parts.hpp"

#include <vise_game.hpp>

#include <optional>
#include <vector>

namespace veyron {

struct Paint {
    std::uint32_t part = 0;
    std::uint32_t slot = 0;
    PaintColor color;
};

std::optional<PaintColor> paint_color(vise::game::NativeInvoker game, std::uint32_t part) noexcept;

class PaintBook {
public:
    static constexpr std::size_t paints_per_tick = 96;

    void read_more(vise::Host host, CarParts& parts) noexcept;
    unsigned progress() const noexcept;
    bool ready() const noexcept { return scan.done() && asked == waiting.count; }
    bool failed() const noexcept { return broken; }
    const Paint* closest(std::uint32_t slot, PaintColor color) const noexcept;

private:
    PaintScan scan;
    HashList waiting;
    std::uint16_t asked = 0;
    std::vector<Paint> paints;
    bool broken = false;
};

}
