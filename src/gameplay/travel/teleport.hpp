#pragma once

#include "gameplay/result.hpp"

#include <vise_game.hpp>

#include <optional>

namespace veyron {

class Teleport {
public:
    ToolResult to_waypoint(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    ToolResult to_landmark(vise::Host host, vise::NativeHandle ped, int index, std::uint64_t now) noexcept;
    ToolResult to_place(vise::Host host, vise::NativeHandle ped, int index, std::uint64_t now) noexcept;
    ToolResult to_ground_below(vise::Host host, vise::NativeHandle ped, vise::Vec3 position,
                               std::uint64_t now) noexcept;
    ToolResult to_spot(vise::Host host, vise::NativeHandle ped, vise::Vec3 position, float heading,
                       std::uint64_t now) noexcept;
    ToolResult undo(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    void cancel(vise::Host host) noexcept;
    bool pending() const noexcept { return target.valid(); }
    bool can_undo() const noexcept { return back.has_value(); }
    unsigned progress() const noexcept { return percent; }

private:
    struct Spot {
        vise::Vec3 position;
        float heading = 0;
    };

    struct Goal {
        vise::Vec3 position;
        std::optional<float> known_z;
        std::optional<float> heading;
        bool find_ground = true;
        float deepest = -200.f;
        bool search_up = false;
    };

    ToolResult start(vise::Host host, vise::NativeHandle ped, const Goal& destination, std::uint64_t now) noexcept;
    std::optional<float> floor(vise::game::NativeInvoker game, bool settled) const noexcept;
    std::optional<float> landing(vise::game::NativeInvoker game, std::uint64_t elapsed) noexcept;
    void finish(vise::Host host) noexcept;

    vise::NativeHandle target{};
    bool in_vehicle = false;
    bool placed = false;
    Goal goal{};
    float facing = 0;
    Spot origin{};
    std::optional<Spot> back;
    std::uint64_t started = 0;
    std::uint64_t placed_at = 0;
    std::optional<std::uint64_t> loaded_after;
    unsigned percent = 0;
};

}
