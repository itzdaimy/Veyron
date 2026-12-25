#include "flight.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace veyron {

using vise::Vec3;

static constexpr float full_turn = 2 * std::numbers::pi_v<float>;
static constexpr float steepest = 1.5f;
static constexpr float turn_rate = 1.9f;
static constexpr float tilt_rate = 0.9f;
static constexpr float zoom_rate = 35.f;
static constexpr float response = 10.f;
static constexpr float boost = 3.f;
static constexpr std::array<float, camera_speed_names.size()> meters_per_second{4, 15, 40, 100};

void Flight::begin(const CameraView& from) noexcept
{
    shot = from;
    face(from.rotation);
    velocity = {};
}

void Flight::face(Vec3 rotation) noexcept
{
    shot.rotation = {std::clamp(rotation.x, -steepest, steepest), 0, rotation.z};
}

void Flight::move(const Steering& steering, CameraSpeed speed, float seconds) noexcept
{
    if (!(seconds > 0))
        return;
    seconds = std::min(seconds, 0.1f);

    auto& [pitch, roll, yaw] = shot.rotation;
    const float turned = turn_rate * seconds * shot.fov / 60.f;
    pitch = std::clamp(pitch + steering.look_up * turned, -steepest, steepest);
    yaw = std::remainder(yaw - steering.turn * turned, full_turn);
    roll = std::remainder(roll + steering.tilt * tilt_rate * seconds, full_turn);
    shot.fov = std::clamp(shot.fov - steering.zoom * zoom_rate * seconds, static_cast<float>(narrowest_fov),
                          static_cast<float>(widest_fov));

    const float ahead = steering.forward * std::cos(pitch);
    Vec3 wanted{steering.right * std::cos(yaw) - ahead * std::sin(yaw),
                steering.right * std::sin(yaw) + ahead * std::cos(yaw),
                steering.up + steering.forward * std::sin(pitch)};
    const float length = std::hypot(wanted.x, wanted.y, wanted.z);
    const float pace = meters_per_second[static_cast<std::size_t>(speed)] * (steering.fast ? boost : 1.f) /
                       std::max(length, 1.f);
    const float blend = 1 - std::exp(-response * seconds);
    const auto glide = [&](float& along, float target, float& at) {
        along += (target * pace - along) * blend;
        at += along * seconds;
    };
    glide(velocity.x, wanted.x, shot.position.x);
    glide(velocity.y, wanted.y, shot.position.y);
    glide(velocity.z, wanted.z, shot.position.z);
}

}
