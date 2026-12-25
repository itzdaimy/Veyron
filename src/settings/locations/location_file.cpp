#include "location_file.hpp"
#include "json/json.hpp"
#include "settings/named_files.hpp"

#include <charconv>
#include <cmath>
#include <format>
#include <numbers>

namespace veyron {

static constexpr float farthest = 20000.f;
static constexpr float lowest = -500.f;
static constexpr float highest = 5000.f;

static std::optional<float> read_number(const Json* value) noexcept
{
    if (!value || !value->is(Json::Kind::number))
        return std::nullopt;
    float number = 0;
    const auto* end = value->text.data() + value->text.size();
    const auto [stop, error] = std::from_chars(value->text.data(), end, number);
    return error == std::errc{} && stop == end && std::isfinite(number) ? std::optional(number) : std::nullopt;
}

static bool on_the_map(const SavedSpot& spot) noexcept
{
    return std::fabs(spot.x) <= farthest && std::fabs(spot.y) <= farthest && spot.z >= lowest && spot.z <= highest;
}

std::optional<LocationFile> read_location(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);
    if (text.size() > largest_named_file)
        return std::nullopt;
    const auto root = parse_json(text);
    if (!root || !root->is(Json::Kind::object) || !read_number(root->get("veyron_location")))
        return std::nullopt;
    const auto* position = root->get("position");
    if (!position || !position->is(Json::Kind::array) || position->items.size() != 3)
        return std::nullopt;

    const auto x = read_number(&position->items[0]);
    const auto y = read_number(&position->items[1]);
    const auto z = read_number(&position->items[2]);
    if (!x || !y || !z)
        return std::nullopt;
    const float heading = read_number(root->get("heading")).value_or(0.f);
    LocationFile file{clean_name(root->string("name")),
                      {*x, *y, *z, std::remainder(heading, 2 * std::numbers::pi_v<float>)}};
    return on_the_map(file.spot) ? std::optional(std::move(file)) : std::nullopt;
}

std::string write_location(std::string_view name, const SavedSpot& spot)
{
    return std::format("{{\n  \"veyron_location\": 1,\n  \"name\": \"{}\",\n  \"position\": [{:.2f}, {:.2f}, {:.2f}],\n"
                       "  \"heading\": {:.3f}\n}}\n", name, spot.x, spot.y, spot.z, spot.heading);
}

}
