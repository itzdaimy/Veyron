#pragma once

#include <vise.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace veyron {

struct GameList {
    std::uint32_t capacity = 0;
    std::uint32_t count = 0;
    std::uint32_t* items = nullptr;
    std::uint64_t spare[2]{};
};

struct PartFunctions {
    std::uintptr_t (*vehicle)(const vise::NativeHandle* handle);
    std::uintptr_t (*component)(std::uint32_t id);
    void (*fitted)(std::uint32_t* part, std::uint32_t id, std::uint32_t slot);
    void (*slots)(std::uint32_t id, GameList* found);
    void (*parts)(std::uint32_t id, std::uint32_t slot, GameList* found);
    void (*release)(void* items);
    const std::uintptr_t* catalog;
    const std::uintptr_t* items;
};

struct HashList {
    static constexpr std::size_t capacity = 512;

    std::array<std::uint32_t, capacity> items{};
    std::uint16_t count = 0;

    std::span<const std::uint32_t> view() const noexcept { return {items.data(), count}; }
    void add(std::uint32_t hash) noexcept
    {
        if (count < capacity)
            items[count++] = hash;
    }
};

struct PaintScan {
    std::uint32_t next = 0;
    std::uint32_t total = 0;

    bool done() const noexcept { return total && next >= total; }
};

inline constexpr std::uint32_t primary_slot = 0xFDB508CB;
inline constexpr std::uint32_t secondary_slot = 0x96853611;
inline constexpr std::uint32_t other_secondary_slot = 0x32A87BF6;
inline constexpr std::uint32_t third_slot = 0x5A3D8325;

class CarParts {
public:
    enum class State : std::uint8_t { unchecked, ready, unknown_build, faulted };

    CarParts() = default;
    explicit CarParts(const PartFunctions& known) noexcept : functions(known), current(State::ready) {}

    State state(vise::Host host) noexcept;
    bool slots(vise::Host host, vise::NativeHandle car, HashList& found) noexcept;
    bool choices(vise::Host host, vise::NativeHandle car, std::uint32_t slot, HashList& found) noexcept;
    std::optional<std::uint32_t> fitted(vise::Host host, vise::NativeHandle car, std::uint32_t slot) noexcept;
    bool find_paints(vise::Host host, PaintScan& scan, HashList& found) noexcept;

private:
    void find_functions(vise::Host host) noexcept;
    void give_up(vise::Host host) noexcept;

    PartFunctions functions{};
    State current = State::unchecked;
};

}
