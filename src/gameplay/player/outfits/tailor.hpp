#pragma once

#include "collection.hpp"
#include "gameplay/result.hpp"

namespace veyron {

class Tailor {
public:
    static constexpr std::uint64_t load_timeout = 5000;
    static constexpr std::uint64_t settle_time = 1000;

    ToolResult measure(vise::Host host, Outfit& outfit) noexcept;
    ToolResult wear(vise::Host host, const Outfit& outfit, std::uint64_t now) noexcept;
    ToolResult undo(vise::Host host, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;

    bool busy() const noexcept { return phase != Phase::idle; }
    unsigned progress() const noexcept { return phase == Phase::loading ? 40 : 80; }
    int worn() const noexcept { return on; }
    int expected() const noexcept { return wanted.count; }

private:
    enum class Phase : std::uint8_t { idle, loading, settling };

    ToolResult prepare(vise::Host host, Character& character) noexcept;
    ToolResult change(vise::Host host, const Outfit& outfit, bool back, std::uint64_t now) noexcept;
    ToolResult load(vise::game::NativeInvoker game, std::uint64_t now) noexcept;
    ToolResult finish(vise::Host host) noexcept;

    OutfitNatives natives;
    Phase phase = Phase::idle;
    vise::NativeHandle ped{};
    std::uint32_t collection = 0xFFFFFFFF;
    vise::NativeHandle blank{};
    Pieces wanted;
    Outfit before;
    Outfit previous;
    bool undoing = false;
    std::uint8_t on = 0;
    std::uint64_t deadline = 0;
};

}
