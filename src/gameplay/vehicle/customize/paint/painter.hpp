#pragma once

#include "book.hpp"
#include "gameplay/result.hpp"
#include "gameplay/vehicle/customize/workshop/part_set.hpp"

#include <array>
#include <optional>

namespace veyron {

struct CarColors {
    std::array<PaintColor, layer_names.size()> colors{};
    std::array<bool, layer_names.size()> known{};
    bool has_third = false;

    bool operator==(const CarColors&) const = default;
};

class Painter {
public:
    static constexpr std::uint64_t change_interval = 150;
    static constexpr std::uint64_t settle_time = 400;

    void prepare(vise::Host host, CarParts& parts) noexcept { book.read_more(host, parts); }
    CarColors read(vise::Host host, CarParts& parts, vise::NativeHandle car) noexcept;
    void paint(vise::NativeHandle target, PaintLayer layer, PaintColor color) noexcept;
    ToolResult update(vise::Host host, CarParts& parts, Originals& originals, std::uint64_t now) noexcept;
    void stop() noexcept;

    bool reading() const noexcept { return waiting() && !book.ready(); }
    unsigned progress() const noexcept { return book.progress(); }

private:
    struct Job {
        std::optional<PaintColor> wanted;
        std::uint32_t slot = 0;
        std::uint32_t part = 0;
        std::uint32_t before = 0;
        std::uint64_t next = 0;
        std::uint64_t check_at = 0;
    };

    bool waiting() const noexcept;
    ToolResult apply(vise::Host host, CarParts& parts, Originals& originals, PaintLayer layer,
                     std::uint64_t now) noexcept;
    ToolResult check(vise::Host host, CarParts& parts, Job& job) noexcept;

    PaintBook book;
    vise::NativeHandle car{};
    std::array<Job, layer_names.size()> jobs{};
};

}
