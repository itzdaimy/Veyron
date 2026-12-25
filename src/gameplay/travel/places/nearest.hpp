#pragma once

#include "catalog/places.hpp"

#include <optional>

namespace veyron::places {

struct Spot {
    float x = 0;
    float y = 0;
};

inline constexpr std::size_t most_of_a_kind = 440;

struct List {
    std::array<std::uint16_t, most_of_a_kind> order{};
    std::uint16_t count = 0;
    Kind kind = Kind::guns;
    bool sorted = false;
};

float distance(const Place& place, Spot from) noexcept;
const Place* nearest(Spot from, float within) noexcept;
void fill(List& list, Kind kind, std::optional<Spot> from) noexcept;
std::size_t search(std::string_view query, std::optional<Spot> from, std::span<std::uint16_t> results) noexcept;

}
