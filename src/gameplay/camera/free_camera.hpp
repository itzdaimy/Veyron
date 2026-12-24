#pragma once

#include "flight.hpp"
#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class FreeCamera {
public:
    ToolResult start(vise::Host host, const CameraOptions& chosen, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, const CameraOptions& chosen, const Steering& steering, float seconds,
                      std::uint64_t now) noexcept;
    ToolResult stop(vise::Host host) noexcept;
    bool active() const noexcept { return held.valid(); }
    vise::Vec3 position() const noexcept { return flight.view().position; }

private:
    ToolResult interruption(vise::Host host) const noexcept;
    ToolResult wait_for_picture(vise::Host host, std::uint64_t now) noexcept;
    void create(vise::game::NativeInvoker game) noexcept;
    void destroy(vise::game::NativeInvoker game) noexcept;
    bool exists(vise::game::NativeInvoker game) const noexcept;
    bool on_screen(vise::game::NativeInvoker game) const noexcept;
    void apply(vise::game::NativeInvoker game) const noexcept;

    Flight flight;
    CameraOptions options;
    std::int32_t camera = -1;
    std::size_t type = 0;
    vise::NativeHandle pilot{};
    vise::NativeHandle held{};
    vise::Vec3 momentum{};
    std::uint64_t started = 0;
    bool showing = false;
};

}
