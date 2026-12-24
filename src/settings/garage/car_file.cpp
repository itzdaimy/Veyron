#include "car_file.hpp"
#include "json/json.hpp"
#include "settings/named_files.hpp"

#include <charconv>
#include <cstdio>
#include <utility>

namespace veyron {

static constexpr std::pair<std::string_view, StancePart> stance_keys[] = {
    {"front_height", StancePart::front_height}, {"rear_height", StancePart::rear_height},
    {"front_camber", StancePart::front_camber}, {"rear_camber", StancePart::rear_camber},
    {"front_width", StancePart::front_width},   {"rear_width", StancePart::rear_width}
};

template <typename Value>
static std::optional<Value> parse(std::string_view text, int base = 10) noexcept
{
    Value value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value, base);
    if (text.empty() || error != std::errc{} || end != text.data() + text.size())
        return std::nullopt;
    return value;
}

static std::optional<int> number(const Json& root, std::string_view key) noexcept
{
    const auto* value = root.get(key);
    return value && value->is(Json::Kind::number) ? parse<int>(value->text) : std::nullopt;
}

static Stance read_stance(const Json& root) noexcept
{
    Stance stance;
    for (const auto& [key, part] : stance_keys) {
        const auto range = range_of(part);
        stance.*member_of(part) = static_cast<std::int16_t>(
            std::clamp(number(root, key).value_or(0), range.lowest, range.highest));
    }
    return stance;
}

static PartSet read_parts(const Json& root) noexcept
{
    PartSet parts;
    const auto* list = root.get("parts");
    if (!list || !list->is(Json::Kind::object))
        return parts;
    for (std::size_t i = 0; i < list->keys.size(); ++i) {
        const auto& value = list->items[i];
        if (!value.is(Json::Kind::string))
            continue;
        const auto slot = parse<std::uint32_t>(list->keys[i], 16);
        const auto part = value.text == "none" ? std::optional(0u) : parse<std::uint32_t>(value.text, 16);
        if (slot && *slot && part)
            parts.add({*slot, *part});
    }
    return parts;
}

std::optional<CarFile> read_car(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);
    if (text.size() > largest_named_file)
        return std::nullopt;
    const auto root = parse_json(text);
    if (!root || !root->is(Json::Kind::object) || !number(*root, "veyron_car"))
        return std::nullopt;

    CarFile file;
    file.name = clean_name(root->string("name"));
    file.car.vehicle = catalog::find_model(root->string("model"));
    if (file.car.vehicle == catalog::no_vehicle)
        return std::nullopt;
    file.car.plate = clean_plate(root->string("plate"));
    if (const auto dirt = number(*root, "dirt"); dirt && *dirt >= 0 && *dirt <= dirtiest)
        file.car.dirt = static_cast<std::uint8_t>(*dirt);
    file.car.stance = read_stance(*root);
    file.car.parts = read_parts(*root);
    return file;
}

std::string write_car(std::string_view name, const SavedCar& car)
{
    const auto* vehicle = catalog::vehicle(car.vehicle);
    std::string text = "{\n  \"veyron_car\": 1";
    const auto add = [&](std::string_view key, const std::string& value) {
        text += ",\n  \"" + std::string(key) + "\": " + value;
    };
    const auto quoted = [](std::string_view value) { return '"' + std::string(value) + '"'; };
    add("name", quoted(name));
    add("model", quoted(vehicle ? vehicle->model : std::string_view{}));
    add("plate", quoted(car.plate.view()));
    if (car.dirt != unknown_dirt)
        add("dirt", std::to_string(car.dirt));
    for (const auto& [key, part] : stance_keys)
        add(key, std::to_string(car.stance.*member_of(part)));

    std::string parts;
    for (const auto item : car.parts.view()) {
        char line[48];
        if (item.part)
            std::snprintf(line, sizeof(line), "\n    \"%08X\": \"%08X\"", item.slot, item.part);
        else
            std::snprintf(line, sizeof(line), "\n    \"%08X\": \"none\"", item.slot);
        parts += (parts.empty() ? "" : ",") + std::string(line);
    }
    add("parts", '{' + parts + (parts.empty() ? "}" : "\n  }"));
    return text + "\n}\n";
}

}
