#pragma once

#include "game/wheels/wheels.hpp"
#include "gameplay/result.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct Stance {
    std::int16_t front_height = 0;
    std::int16_t rear_height = 0;
    std::int16_t front_camber = 0;
    std::int16_t rear_camber = 0;
    std::int16_t front_width = 0;
    std::int16_t rear_width = 0;

    bool operator==(const Stance&) const = default;
};

enum class StancePart : std::uint8_t {
    none, preset, front_height, rear_height, front_camber, rear_camber, front_width, rear_width
};

struct StanceRange {
    int lowest;
    int highest;
    int step;
};

inline constexpr StanceRange height_range{-120, 120, 10};
inline constexpr StanceRange camber_range{-15, 8, 1};
inline constexpr StanceRange width_range{-120, 200, 10};

struct StancePreset {
    std::string_view name;
    Stance stance;
};

inline constexpr std::array<StancePreset, 4> stance_presets = {{
    {"Stock", {}},
    {"Low", {-40, -40, -2, -2, 10, 10}},
    {"Slammed", {-90, -90, -8, -10, 40, 50}},
    {"Lifted", {90, 90, 0, 0, 60, 60}}
}};

constexpr StanceRange range_of(StancePart part) noexcept
{
    switch (part) {
    case StancePart::front_camber:
    case StancePart::rear_camber: return camber_range;
    case StancePart::front_width:
    case StancePart::rear_width: return width_range;
    default: return height_range;
    }
}

constexpr std::int16_t Stance::* member_of(StancePart part) noexcept
{
    switch (part) {
    case StancePart::front_height: return &Stance::front_height;
    case StancePart::rear_height: return &Stance::rear_height;
    case StancePart::front_camber: return &Stance::front_camber;
    case StancePart::rear_camber: return &Stance::rear_camber;
    case StancePart::front_width: return &Stance::front_width;
    case StancePart::rear_width: return &Stance::rear_width;
    default: return nullptr;
    }
}

constexpr Stance within_limits(Stance stance) noexcept
{
    for (int part = static_cast<int>(StancePart::front_height); part <= static_cast<int>(StancePart::rear_width); ++part) {
        const auto range = range_of(static_cast<StancePart>(part));
        auto& value = stance.*member_of(static_cast<StancePart>(part));
        value = static_cast<std::int16_t>(std::clamp<int>(value, range.lowest, range.highest));
    }
    return stance;
}

class StanceKeeper {
public:
    static constexpr std::uint64_t check_interval = 1000;

    StanceKeeper() = default;
    explicit StanceKeeper(const Wheels& known) noexcept : wheels(known) {}

    ToolResult problem(vise::Host host) noexcept;
    ToolResult set(vise::Host host, vise::NativeHandle car, const Stance& wanted, std::uint64_t now) noexcept;
    void update(vise::Host host, std::uint64_t now) noexcept;
    Stance of(vise::NativeHandle car) const noexcept { return car.valid() && car == owner ? current : Stance{}; }

private:
    ToolResult apply(vise::Host host, const Stance& wanted) noexcept;
    void let_go(vise::Host host) noexcept;

    Wheels wheels;
    vise::NativeHandle owner{};
    Stance current;
    FourWheels stock{};
    FourWheels applied{};
    std::uint64_t next = 0;
};

}
