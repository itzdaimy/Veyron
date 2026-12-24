#include "gameplay/travel/places/nearest.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

int main()
{
    using namespace veyron::places;
    const auto known = all();
    CHECK(known.size() > 850 && known.size() < nowhere && !place(nowhere));
    std::size_t total = 0;
    for (std::size_t kind = 0; kind < kind_names.size(); ++kind) {
        const auto group = of(static_cast<Kind>(kind));
        CHECK(!group.empty() && group.size() <= most_of_a_kind);
        total += group.size();
        for (const auto& entry : group) {
            CHECK(static_cast<std::size_t>(entry.kind) == kind && !entry.name.empty());
            CHECK(std::abs(entry.x) < 10000 && std::abs(entry.y) < 10000 && std::abs(entry.z) < 400);
            CHECK(!short_name(entry).empty() && short_name(entry).size() <= 41);
        }
    }
    CHECK(total == known.size());

    List list;
    fill(list, Kind::food, std::nullopt);
    CHECK(!list.sorted && list.count == of(Kind::food).size() && known[list.order[0]].kind == Kind::food);
    const Spot here{-800, 1000};
    fill(list, Kind::food, here);
    CHECK(list.sorted);
    for (int i = 1; i < list.count; ++i)
        CHECK(distance(known[list.order[i - 1]], here) <= distance(known[list.order[i]], here));

    std::array<std::uint16_t, 50> results{};
    CHECK(search("  ", here, results) == 0 && search("zzzz", here, results) == 0);
    CHECK(search("DEJA BREW", here, results) >= 1 && known[results[0]].name.starts_with("D\xC3\xA9j\xC3\xA0"));
    const auto found = search("pay n spray", here, results);
    CHECK(found == of(Kind::garages).size());
    for (std::size_t i = 1; i < found; ++i)
        CHECK(distance(known[results[i - 1]], here) <= distance(known[results[i]], here));
    CHECK(search("gym", here, results) >= 13 && search("a", here, results) == results.size());
    std::puts("places tests passed");
}
