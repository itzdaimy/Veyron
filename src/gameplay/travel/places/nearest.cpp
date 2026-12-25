#include "nearest.hpp"
#include "text/fold.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace veyron::places {

namespace {

struct Words {
    std::array<char, 80> text{};
    std::size_t length = 0;

    void add(std::string_view part) noexcept
    {
        text::fold(part, [this](char letter) {
            if (length < text.size())
                text[length++] = letter;
        });
    }

    std::string_view view() const noexcept { return {text.data(), length}; }
};

bool matches(const Place& place, std::string_view query) noexcept
{
    Words words;
    words.add(place.name);
    words.add(" ");
    words.add(kind_names[static_cast<std::size_t>(place.kind)]);
    while (!query.empty()) {
        const auto space = query.find(' ');
        if (words.view().find(query.substr(0, space)) == std::string_view::npos)
            return false;
        query.remove_prefix(space == std::string_view::npos ? query.size() : space + 1);
    }
    return true;
}

template <typename Range>
void sort_nearest(Range&& found, Spot from) noexcept
{
    const auto known = all();
    std::sort(found.begin(), found.end(), [&](std::uint16_t a, std::uint16_t b) {
        const float first = distance(known[a], from);
        const float second = distance(known[b], from);
        return first == second ? a < b : first < second;
    });
}

}

float distance(const Place& place, Spot from) noexcept
{
    return std::hypot(place.x - from.x, place.y - from.y);
}

const Place* nearest(Spot from, float within) noexcept
{
    const Place* closest = nullptr;
    for (const auto& place : all()) {
        if (const float away = distance(place, from); away <= within) {
            within = away;
            closest = &place;
        }
    }
    return closest;
}

void fill(List& list, Kind kind, std::optional<Spot> from) noexcept
{
    const auto known = of(kind);
    list.kind = kind;
    list.count = static_cast<std::uint16_t>(std::min(known.size(), list.order.size()));
    list.sorted = from.has_value();
    const auto found = std::span(list.order).first(list.count);
    std::iota(found.begin(), found.end(), static_cast<std::uint16_t>(known.data() - all().data()));
    if (from)
        sort_nearest(found, *from);
}

std::size_t search(std::string_view query, std::optional<Spot> from, std::span<std::uint16_t> results) noexcept
{
    Words wanted;
    wanted.add(query);
    if (wanted.view().find_first_not_of(' ') == std::string_view::npos)
        return 0;

    std::array<std::uint16_t, 1024> found{};
    std::size_t count = 0;
    const auto known = all();
    for (std::size_t i = 0; i < known.size() && count < found.size(); ++i) {
        if (matches(known[i], wanted.view()))
            found[count++] = static_cast<std::uint16_t>(i);
    }
    if (from)
        sort_nearest(std::span(found).first(count), *from);
    count = std::min(count, results.size());
    std::copy_n(found.begin(), count, results.begin());
    return count;
}

}
