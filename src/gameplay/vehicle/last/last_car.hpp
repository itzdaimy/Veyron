#pragma once

#include "gameplay/result.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class LastCar {
public:
    static constexpr std::uint64_t watch_interval = 1000;
    static constexpr std::uint64_t settle_time = 1500;

    void watch(vise::Host host, std::uint64_t now) noexcept;
    ToolResult find(vise::game::NativeInvoker game, vise::NativeHandle ped, vise::NativeHandle& found) noexcept;
    ToolResult bring(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    void cancel(vise::Host host) noexcept;

    bool pending() const noexcept { return moving.valid(); }
    std::uint16_t vehicle() const noexcept { return catalog::find_hash(model); }

private:
    void remember(vise::game::NativeInvoker game, vise::NativeHandle handle) noexcept;

    vise::NativeHandle car{};
    std::uint64_t model = 0;
    std::uint64_t next = 0;
    vise::NativeHandle moving{};
    std::uint64_t moved_at = 0;
};

}
