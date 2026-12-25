#pragma once

#include "options.hpp"
#include "input/flight.hpp"

#include <vise_game.hpp>

namespace veyron {

struct CameraView {
    vise::Vec3 position{};
    vise::Vec3 rotation{};
    float fov = 60;
};

class Flight {
public:
    void begin(const CameraView& from) noexcept;
    void move(const Steering& steering, CameraSpeed speed, float seconds) noexcept;
    void set_fov(float fov) noexcept { shot.fov = fov; }
    void place(vise::Vec3 position) noexcept { shot.position = position; }
    void face(vise::Vec3 rotation) noexcept;
    const CameraView& view() const noexcept { return shot; }

private:
    CameraView shot;
    vise::Vec3 velocity{};
};

}
