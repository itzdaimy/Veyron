#pragma once

#include <cstdint>

#include <vise.hpp>
#include "law/heat.hpp"
#include "result.hpp"
#include "travel/saved/spot.hpp"
#include "travel/teleport.hpp"
#include "vehicle/last/last_car.hpp"
#include "world/weather.hpp"

namespace veyron {

class Gameplay {
public:
    ToolResult run(vise::Host host, Tool tool, int choice, std::uint64_t now) noexcept;
    ToolResult land_below(vise::Host host, vise::Vec3 position, std::uint64_t now) noexcept;
    ToolResult go_to(vise::Host host, const SavedSpot& spot, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, std::uint64_t now) noexcept;
    void watch(vise::Host host, std::uint64_t now) noexcept { car.watch(host, now); }
    std::uint16_t last_vehicle() const noexcept { return car.vehicle(); }
    bool pending() const noexcept
    {
        return player.valid() || travel.pending() || weather.pending() || car.pending();
    }
    bool traveling() const noexcept { return travel.pending(); }
    unsigned progress() const noexcept { return travel.pending() ? travel.progress() : heat.progress(); }
    void cancel(vise::Host host) noexcept
    {
        stop_heat_check();
        travel.cancel(host);
        weather.cancel();
        car.cancel(host);
    }

private:
    ToolResult check_wanted(vise::Host host, std::uint64_t now) noexcept;
    ToolResult clear_wanted(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    ToolResult go_to_car(vise::Host host, vise::NativeHandle ped, std::uint64_t now) noexcept;
    void stop_heat_check() noexcept
    {
        player = {};
        heat.cancel();
    }
    vise::NativeHandle player{};
    HeatSearch heat;
    Teleport travel;
    WeatherChange weather;
    LastCar car;
    std::uint64_t started = 0;
    std::uint64_t check_at = 0;
    bool had_stars = false;
    bool retried = false;
    bool searched = false;
};

}
