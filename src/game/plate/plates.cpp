#include "plates.hpp"
#include "game/memory/image.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace veyron {

using vise::NativeHandle;

namespace {

constexpr memory::Opening openings[] = {
    {0x00D35050, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x76, 0x22, 0x70, 0xFF, 0x48, 0x85, 0xC0, 0x74, 0x1E, 0x48}},
    {0x04EC8C40, {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E, 0x00, 0x3D, 0x00, 0x00, 0x04, 0x00, 0x75, 0x3A, 0x81, 0xE1}},
    {0x0037D880, {0x48, 0x83, 0xE1, 0xF0, 0x48, 0x8B, 0x41, 0x28, 0x48, 0x85, 0xC0, 0x74, 0x12, 0x8B, 0x88, 0x54}},
    {0x038A34C0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xB9, 0x88, 0x00, 0x00}},
    {0x03D3B2B0, {0x48, 0x83, 0xE1, 0xF0, 0x48, 0x8B, 0x41, 0x28, 0x48, 0x85, 0xC0, 0x74, 0x15, 0x49, 0x89, 0xD0}},
    {0x012941F0, {0x48, 0x8B, 0x81, 0x88, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x91, 0x80, 0x00, 0x00, 0x00, 0x48, 0x89}},
    {0x04E68150, {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E, 0x00, 0x3D, 0x00, 0x00, 0x04, 0x00, 0x75, 0x3A, 0x81, 0xE1}}
};

constexpr std::uintptr_t vehicle_id = 0x9C;
constexpr std::uintptr_t visual_owner = 0x08;
constexpr std::uintptr_t data_font = 0x88;
constexpr std::uintptr_t parts_text = 0x508;
constexpr std::uintptr_t parts_flags = 0x510;

enum class Access : std::uint8_t { done, missing, fault };

struct Located {
    std::uint32_t id = 0;
    std::uintptr_t owner = 0;
    std::uintptr_t data = 0;
};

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

bool locate(const PlateFunctions& game, const NativeHandle& car, Located& plate)
{
    alignas(16) const NativeHandle handle = car;
    const auto vehicle = game.vehicle(&handle);
    plate.id = vehicle ? value_at<std::uint32_t>(vehicle + vehicle_id) : 0;
    const auto visual = plate.id ? game.visual(plate.id) : 0;
    plate.owner = visual ? value_at<std::uintptr_t>(visual + visual_owner) : 0;
    plate.data = plate.owner ? game.data(plate.owner) : 0;
    return plate.data && value_at<std::uintptr_t>(plate.data + data_font);
}

Access guarded_read(const PlateFunctions& game, const NativeHandle& car, char* letters) noexcept
{
    __try {
        Located plate;
        const char* shown = locate(game, car, plate) ? game.text(plate.data) : nullptr;
        if (!shown)
            return Access::missing;
        std::memcpy(letters, shown, PlateText::longest);
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

Access guarded_write(const PlateFunctions& game, const NativeHandle& car, const char* text) noexcept
{
    __try {
        Located plate;
        if (!locate(game, car, plate) || game.set(plate.data, text, 0, int{PlateText::longest}) <= 0)
            return Access::missing;
        game.apply(plate.owner, plate.data);
        const char* shown = game.text(plate.data);
        const auto parts = game.parts(plate.id);
        if (shown && parts) {
            std::memcpy(reinterpret_cast<void*>(parts + parts_text), shown, PlateText::longest);
            *reinterpret_cast<std::uint8_t*>(parts + parts_flags) |= 1;
        }
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

}

void Plates::find_functions(vise::Host host) noexcept
{
    current = State::unknown_build;
    const auto image = memory::known_image(host);
    if (!image || !image->base_address) {
        host.log(VISE_LOG_WARN, "Veyron: custom plates are off, this game image is not the known 1.0.2.1");
        return;
    }
    const auto base = static_cast<std::uintptr_t>(image->base_address);
    if (const auto* changed = memory::first_difference(base, openings)) {
        char message[96];
        std::snprintf(message, sizeof(message), "Veyron: custom plates are off, the game code at 0x%08X is different",
                      changed->offset);
        host.log(VISE_LOG_WARN, message);
        return;
    }
    connect(functions.vehicle, base, openings[0]);
    connect(functions.visual, base, openings[1]);
    connect(functions.data, base, openings[2]);
    connect(functions.set, base, openings[3]);
    connect(functions.apply, base, openings[4]);
    connect(functions.text, base, openings[5]);
    connect(functions.parts, base, openings[6]);
    current = State::ready;
}

void Plates::give_up(vise::Host host) noexcept
{
    current = State::faulted;
    host.log(VISE_LOG_WARN, "Veyron: a plate call failed, custom plates are off for this session");
}

Plates::State Plates::state(vise::Host host) noexcept
{
    if (current == State::unchecked)
        find_functions(host);
    return current;
}

PlateText Plates::read(vise::Host host, NativeHandle car) noexcept
{
    if (state(host) != State::ready)
        return {};
    char letters[PlateText::longest + 1]{};
    const auto access = guarded_read(functions, car, letters);
    if (access == Access::fault)
        give_up(host);
    return access == Access::done ? clean_plate(letters) : PlateText{};
}

bool Plates::write(vise::Host host, NativeHandle car, const PlateText& text) noexcept
{
    if (text.empty() || state(host) != State::ready)
        return false;
    const auto access = guarded_write(functions, car, text.letters.data());
    if (access == Access::fault)
        give_up(host);
    return access == Access::done;
}

}
