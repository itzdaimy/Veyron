#pragma once

#include "loadout/loadout.hpp"

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Armory {
public:
    static constexpr std::uint64_t remove_timeout = 750;
    static constexpr std::uint64_t fit_timeout = 1000;
    static constexpr std::uint64_t swap_timeout = 3000;
    static constexpr std::uint64_t retry_time = 250;
    static constexpr std::uint64_t settle_time = 200;

    ToolResult give(vise::Host host, std::uint32_t weapon, std::uint64_t now) noexcept;
    ToolResult equip(vise::Host host, const Loadout& loadout, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;

    bool busy() const noexcept { return phase != Phase::idle; }
    unsigned progress() const noexcept;
    int arrived() const noexcept { return received; }
    int expected() const noexcept { return wanted.count; }
    std::uint32_t weapon() const noexcept { return single ? wanted.weapons[0] : 0; }

private:
    enum class Phase : std::uint8_t { idle, clearing, fitting, swapping, settling };

    ToolResult begin(vise::Host host, const Loadout& weapons, bool one, std::uint64_t now) noexcept;
    bool resolve(vise::Host host) noexcept;
    void clear(vise::game::NativeInvoker game, std::uint64_t now) noexcept;
    void deliver(vise::game::NativeInvoker game, std::uint64_t now) noexcept;
    void start_delivery(vise::game::NativeInvoker game, std::uint64_t now) noexcept;
    void next_item(std::uint64_t now) noexcept;
    void enter(Phase next, std::uint64_t until) noexcept;
    ToolResult finish(vise::game::NativeInvoker game) noexcept;

    std::uint64_t give_native = 0;
    Phase phase = Phase::idle;
    vise::NativeHandle ped{};
    Loadout wanted;
    Loadout before;
    Loadout queue;
    bool single = false;
    bool asked = false;
    std::uint8_t current = 0;
    std::uint8_t received = 0;
    std::uint8_t held = 0;
    std::uint8_t attempt = 0;
    std::uint8_t removals = 0;
    std::uint64_t deadline = 0;
    std::uint64_t next_request = 0;
};

}
