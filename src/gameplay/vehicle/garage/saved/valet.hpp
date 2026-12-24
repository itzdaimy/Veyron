#pragma once

#include "saved_car.hpp"
#include "game/plate/plates.hpp"
#include "gameplay/result.hpp"
#include "gameplay/vehicle/customize/plate/plate.hpp"
#include "gameplay/vehicle/customize/workshop/workshop.hpp"

namespace veyron {

struct CarTools {
    Workshop workshop;
    StanceKeeper stance;
    Plates plates;
    PlateFitter fitter;
};

ToolResult look_over(vise::Host host, CarTools& tools, bool lent_nitrous, SavedCar& saved) noexcept;

class Valet {
public:
    void expect(const SavedCar& saved) noexcept;
    void forget() noexcept;
    ToolResult deliver(vise::Host host, CarTools& tools, vise::NativeHandle spawned) noexcept;
    ToolResult put_on(vise::Host host, CarTools& tools, const SavedCar& saved) noexcept;
    void finish(vise::Host host, CarTools& tools, std::uint64_t now) noexcept;

    bool expecting() const noexcept { return waiting; }
    bool expecting(std::uint16_t vehicle) const noexcept { return waiting && order.vehicle == vehicle; }

private:
    ToolResult begin(vise::Host host, CarTools& tools, vise::NativeHandle target, bool remember) noexcept;

    SavedCar order;
    bool waiting = false;
    vise::NativeHandle car{};
};

}
