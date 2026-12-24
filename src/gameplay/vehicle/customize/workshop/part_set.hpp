#pragma once

#include <vise.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace veyron {

struct FittedPart {
    std::uint32_t slot = 0;
    std::uint32_t part = 0;

    bool operator==(const FittedPart&) const = default;
};

struct PartSet {
    static constexpr std::size_t capacity = 200;

    std::array<FittedPart, capacity> items{};
    std::uint8_t count = 0;

    std::span<const FittedPart> view() const noexcept { return {items.data(), count}; }

    bool operator==(const PartSet&) const = default;

    std::optional<std::uint32_t> in(std::uint32_t slot) const noexcept
    {
        const auto held = view();
        const auto found = std::find_if(held.begin(), held.end(), [slot](FittedPart item) { return item.slot == slot; });
        return found == held.end() ? std::nullopt : std::optional(found->part);
    }

    bool add(FittedPart item) noexcept
    {
        if (count == capacity || in(item.slot))
            return false;
        items[count++] = item;
        return true;
    }
};

class Originals {
public:
    static constexpr std::size_t most_cars = 4;

    void remember(vise::NativeHandle car, FittedPart part) noexcept
    {
        auto found = std::find_if(cars.begin(), cars.end(), [car](const Car& known) { return known.handle == car; });
        if (found == cars.end()) {
            std::rotate(cars.begin(), cars.end() - 1, cars.end());
            found = cars.begin();
            *found = {car, {}};
        }
        found->parts.add(part);
    }

    const PartSet* of(vise::NativeHandle car) const noexcept
    {
        const auto found = std::find_if(cars.begin(), cars.end(), [car](const Car& known) { return known.handle == car; });
        return car.valid() && found != cars.end() ? &found->parts : nullptr;
    }

private:
    struct Car {
        vise::NativeHandle handle{};
        PartSet parts;
    };

    std::array<Car, most_cars> cars{};
};

}
