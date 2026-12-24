#pragma once

#include "fitter.hpp"
#include "shelf.hpp"
#include "gameplay/result.hpp"
#include "gameplay/vehicle/customize/paint/painter.hpp"

namespace veyron {

inline constexpr std::uint32_t factory_part = 0;

class Workshop {
public:
    Workshop() = default;
    explicit Workshop(const CarParts& known) noexcept : parts(known) {}

    ToolResult problem(vise::Host host) noexcept;
    PartShelf shelf(vise::Host host, vise::NativeHandle car) noexcept;
    void open_slot(vise::Host host, vise::NativeHandle car, std::uint8_t slot, PartShelf& shelf) noexcept;
    CarColors colors(vise::Host host, vise::NativeHandle car) noexcept { return painter.read(host, parts, car); }
    PartSet everything_on(vise::Host host, vise::NativeHandle car) noexcept;

    void prepare_paints(vise::Host host) noexcept { painter.prepare(host, parts); }
    ToolResult fit(vise::Host host, std::uint8_t slot, std::uint32_t part) noexcept;
    ToolResult full_upgrade(vise::Host host) noexcept;
    ToolResult back_to_stock(vise::Host host) noexcept;
    ToolResult paint(vise::Host host, PaintLayer layer, PaintColor color) noexcept;
    ToolResult original_paint(vise::Host host) noexcept;
    ToolResult put_on(vise::Host host, vise::NativeHandle car, const PartSet& saved, bool remember) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;

    bool busy() const noexcept { return fitter.busy(); }
    bool reading_paints() const noexcept { return painter.reading(); }
    unsigned progress() const noexcept { return painter.reading() ? painter.progress() : fitter.progress(); }
    int taken() const noexcept { return fitter.taken(); }
    int wanted() const noexcept { return fitter.wanted(); }

private:
    enum class Work : std::uint8_t { none, part, upgrade, stock, paint, saved };

    ToolResult find_car(vise::Host host, vise::NativeHandle& car) noexcept;
    ToolResult begin(Work kind, vise::NativeHandle car, const PartSet& wanted, bool remember = true) noexcept;
    ToolResult put_back(vise::Host host, Work kind) noexcept;
    ToolResult finished() const noexcept;

    CarParts parts;
    Fitter fitter;
    Painter painter;
    Originals originals;
    Work work = Work::none;
    bool remembering = false;
};

}
