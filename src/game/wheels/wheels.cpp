#include "wheels.hpp"
#include "game/memory/image.hpp"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>

namespace veyron {

using vise::NativeHandle;

namespace {

constexpr memory::Opening openings[] = {
    {0x00D35050, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x76, 0x22, 0x70, 0xFF, 0x48, 0x85, 0xC0, 0x74, 0x1E, 0x48}},
    {0x0515D910, {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E, 0x00, 0x3D, 0x00, 0x00, 0x04, 0x00, 0x75, 0x3A, 0x81, 0xE1}},
    {0x0552ACC0, {0x41, 0x89, 0xD0, 0x41, 0x8D, 0x40, 0xE2, 0x83, 0xF8, 0x15, 0x77, 0x21, 0x89, 0xC0, 0x0F, 0xB6}},
    {0x024F1DD0, {0xC5, 0xFA, 0x11, 0x49, 0x48, 0xE9, 0xE6, 0xFC, 0xD1, 0x02, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}},
    {0x053D5CF0, {0x56, 0x48, 0x83, 0xEC, 0x40, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x30, 0xC5, 0xF8, 0x29, 0x74, 0x24}},
    {0x05125B00, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x50, 0x01}},
    {0x04F527C0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x78}}
};

constexpr std::array<std::uint32_t, 4> wheel_bones = {30, 31, 32, 33};
constexpr std::uint32_t slots_per_wheel = 7;
constexpr std::uintptr_t slot_size = 0x90;
constexpr std::uintptr_t tilt_size = 0x30;

constexpr std::uintptr_t vehicle_id = 0x9C;
constexpr std::uintptr_t axle_flags = 0x10;
constexpr std::uintptr_t axle_wheels = 0x94;
constexpr std::uint32_t lowered_by_game = 1;

constexpr std::uintptr_t wheel_rig = 0xC00;
constexpr std::uintptr_t wheel_override = 0xC08;
constexpr std::uintptr_t wheel_slot_room = 0xC10;
constexpr std::uintptr_t wheel_slot_count = 0xC14;
constexpr std::uintptr_t wheel_first_place = 0xC60;
constexpr std::uintptr_t wheel_slot = 0x1010;
constexpr std::uintptr_t wheel_owner = 0x1160;
constexpr std::uintptr_t wheel_suspension = 0x1180;
constexpr std::uintptr_t wheel_changed = 0x1199;
constexpr std::uint8_t changed_bit = 0x08;

constexpr std::uintptr_t suspension_info = 0x08;
constexpr std::uintptr_t suspension_height = 0x48;
constexpr std::uintptr_t suspension_extra = 0x4C;
constexpr std::uintptr_t info_height = 0x9C;

using Access = Wheels::Access;

template <typename Function>
void connect(Function& function, std::uintptr_t base, const memory::Opening& opening) noexcept
{
    function = reinterpret_cast<Function>(base + opening.offset);
}

template <typename Value>
Value value_at(std::uintptr_t address)
{
    return *reinterpret_cast<const volatile Value*>(address);
}

bool within(float value, float limit) noexcept
{
    return std::isfinite(value) && std::fabs(value) <= limit;
}

bool sound(const WheelTilt& tilt) noexcept
{
    for (std::size_t row = 0; row < tilt.rows.size(); row += 4) {
        float length = 0;
        for (std::size_t i = row; i < row + 4; ++i) {
            if (!within(tilt.rows[i], 5))
                return false;
            if (i < row + 3)
                length += tilt.rows[i] * tilt.rows[i];
        }
        if (length < 0.0625f || length > 16)
            return false;
    }
    return true;
}

bool sound(const Wheel& wheel) noexcept
{
    return within(wheel.height, 1) && within(wheel.sideways, 5) && sound(wheel.tilt);
}

bool read_wheel(std::uintptr_t address, std::uintptr_t vehicle, Wheel& wheel)
{
    if (!address || value_at<std::uintptr_t>(address + wheel_owner) != vehicle)
        return false;
    const auto suspension = value_at<std::uintptr_t>(address + wheel_suspension);
    const auto count = value_at<std::uint32_t>(address + wheel_slot_count);
    const auto slot = value_at<std::uint32_t>(address + wheel_slot);
    if (!suspension || !value_at<std::uintptr_t>(suspension + suspension_info) ||
        !value_at<std::uintptr_t>(address + wheel_override) ||
        value_at<std::uint32_t>(address + wheel_slot_room) != slots_per_wheel || !count || count > slots_per_wheel ||
        slot >= count)
        return false;
    wheel.address = address;
    wheel.suspension = suspension;
    wheel.place = address + wheel_first_place + slot * slot_size;
    wheel.height = value_at<float>(suspension + suspension_height);
    wheel.sideways = value_at<float>(wheel.place);
    std::memcpy(&wheel.tilt, reinterpret_cast<const void*>(wheel.place - tilt_size), sizeof(wheel.tilt));
    return true;
}

bool all_different(const FourWheels& wheels) noexcept
{
    for (std::size_t i = 0; i < wheels.size(); ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (wheels[i].address == wheels[j].address || wheels[i].suspension == wheels[j].suspension)
                return false;
        }
    }
    return true;
}

Access guarded_read(const WheelFunctions& game, const NativeHandle& car, FourWheels& wheels) noexcept
{
    __try {
        alignas(16) const NativeHandle handle = car;
        const auto vehicle = game.vehicle(&handle);
        const auto id = vehicle ? value_at<std::uint32_t>(vehicle + vehicle_id) : 0;
        const auto axles = id ? game.axles(id) : 0;
        if (!axles)
            return Access::missing;
        if (value_at<std::uint32_t>(axles + axle_wheels) != wheels.size())
            return Access::not_four;
        if (value_at<std::uint32_t>(axles + axle_flags) & lowered_by_game)
            return Access::already_lowered;
        for (std::size_t i = 0; i < wheels.size(); ++i) {
            if (!read_wheel(game.wheel(reinterpret_cast<void*>(axles), wheel_bones[i]), vehicle, wheels[i]) ||
                !sound(wheels[i]))
                return Access::missing;
        }
        return all_different(wheels) ? Access::done : Access::missing;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

Access guarded_write(const WheelFunctions& game, const Wheel& wheel) noexcept
{
    __try {
        const auto info = value_at<std::uintptr_t>(wheel.suspension + suspension_info);
        const float shown = value_at<float>(info + info_height) + wheel.height +
                            value_at<float>(wheel.suspension + suspension_extra);
        if (!std::isfinite(shown))
            return Access::missing;
        *reinterpret_cast<volatile float*>(wheel.place) = wheel.sideways;
        std::memcpy(reinterpret_cast<void*>(wheel.place - tilt_size), &wheel.tilt, sizeof(wheel.tilt));
        *reinterpret_cast<std::uint8_t*>(wheel.address + wheel_changed) |= changed_bit;
        game.set_height(wheel.suspension, wheel.height);
        game.show_height(wheel.address + wheel_rig, shown);
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

}

void Wheels::find_functions(vise::Host host) noexcept
{
    current = State::unknown_build;
    const auto image = memory::known_image(host);
    if (!image || !image->base_address) {
        host.log(VISE_LOG_WARN, "Veyron: stance is off, this game image is not the known 1.0.2.1");
        return;
    }
    const auto base = static_cast<std::uintptr_t>(image->base_address);
    if (const auto* changed = memory::first_difference(base, openings)) {
        char message[96];
        std::snprintf(message, sizeof(message), "Veyron: stance is off, the game code at 0x%08X is different",
                      changed->offset);
        host.log(VISE_LOG_WARN, message);
        return;
    }
    connect(functions.vehicle, base, openings[0]);
    connect(functions.axles, base, openings[1]);
    connect(functions.wheel, base, openings[2]);
    connect(functions.set_height, base, openings[3]);
    connect(functions.show_height, base, openings[4]);
    current = State::ready;
}

Wheels::State Wheels::state(vise::Host host) noexcept
{
    if (current == State::unchecked)
        find_functions(host);
    return current;
}

Wheels::Access Wheels::checked(vise::Host host, Access access) noexcept
{
    if (access == Access::fault) {
        current = State::faulted;
        host.log(VISE_LOG_WARN, "Veyron: a wheel call failed, stance is off for this session");
    }
    return access;
}

Wheels::Access Wheels::read(vise::Host host, NativeHandle car, FourWheels& wheels) noexcept
{
    if (state(host) != State::ready)
        return Access::missing;
    return checked(host, guarded_read(functions, car, wheels));
}

Wheels::Access Wheels::write(vise::Host host, const Wheel& wheel) noexcept
{
    if (state(host) != State::ready || !sound(wheel))
        return Access::missing;
    return checked(host, guarded_write(functions, wheel));
}

}
