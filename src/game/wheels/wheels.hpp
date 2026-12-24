#pragma once

#include <vise.hpp>

#include <array>
#include <cstdint>

namespace veyron {

struct WheelFunctions {
    std::uintptr_t (*vehicle)(const vise::NativeHandle* handle);
    std::uintptr_t (*axles)(std::uint32_t id);
    std::uintptr_t (*wheel)(void* axles, std::uint32_t bone);
    void (*set_height)(std::uintptr_t suspension, float height);
    void (*show_height)(std::uintptr_t rig, float height);
};

struct WheelTilt {
    std::array<float, 12> rows{};
};

struct Wheel {
    std::uintptr_t address = 0;
    std::uintptr_t suspension = 0;
    std::uintptr_t place = 0;
    float height = 0;
    float sideways = 0;
    WheelTilt tilt;
};

using FourWheels = std::array<Wheel, 4>;

constexpr bool is_left(std::size_t wheel) noexcept { return wheel % 2 == 0; }
constexpr bool is_front(std::size_t wheel) noexcept { return wheel < 2; }

class Wheels {
public:
    enum class State : std::uint8_t { unchecked, ready, unknown_build, faulted };
    enum class Access : std::uint8_t { done, missing, not_four, already_lowered, fault };

    Wheels() = default;
    explicit Wheels(const WheelFunctions& known) noexcept : functions(known), current(State::ready) {}

    State state(vise::Host host) noexcept;
    Access read(vise::Host host, vise::NativeHandle car, FourWheels& wheels) noexcept;
    Access write(vise::Host host, const Wheel& wheel) noexcept;

private:
    void find_functions(vise::Host host) noexcept;
    Access checked(vise::Host host, Access access) noexcept;

    WheelFunctions functions{};
    State current = State::unchecked;
};

}
