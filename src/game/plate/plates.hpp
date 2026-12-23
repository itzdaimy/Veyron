#pragma once

#include "text.hpp"

#include <vise.hpp>

#include <cstdint>

namespace veyron {

struct PlateFunctions {
    std::uintptr_t (*vehicle)(const vise::NativeHandle* handle);
    std::uintptr_t (*visual)(std::uint32_t id);
    std::uintptr_t (*data)(std::uintptr_t owner);
    int (*set)(std::uintptr_t data, const char* text, int first, int length);
    void (*apply)(std::uintptr_t owner, std::uintptr_t data);
    const char* (*text)(std::uintptr_t data);
    std::uintptr_t (*parts)(std::uint32_t id);
};

class Plates {
public:
    enum class State : std::uint8_t { unchecked, ready, unknown_build, faulted };

    Plates() = default;
    explicit Plates(const PlateFunctions& known) noexcept : functions(known), current(State::ready) {}

    State state(vise::Host host) noexcept;
    PlateText read(vise::Host host, vise::NativeHandle car) noexcept;
    bool write(vise::Host host, vise::NativeHandle car, const PlateText& text) noexcept;

private:
    void find_functions(vise::Host host) noexcept;
    void give_up(vise::Host host) noexcept;

    PlateFunctions functions{};
    State current = State::unchecked;
};

}
