#include "outfit_file.hpp"
#include "json/json.hpp"
#include "settings/named_files.hpp"

#include <charconv>
#include <cstdio>

namespace veyron {

static std::optional<std::uint32_t> read_hash(std::string_view text) noexcept
{
    std::uint32_t hash = 0;
    const auto* end = text.data() + text.size();
    const auto [stop, error] = std::from_chars(text.data(), end, hash, 16);
    return error == std::errc{} && stop == end ? std::optional(hash) : std::nullopt;
}

static Character read_character(std::string_view name) noexcept
{
    for (const auto character : {Character::jason, Character::lucia}) {
        if (same_name(name, name_of(character)))
            return character;
    }
    return Character::none;
}

static Pieces read_clothes(const Json* list) noexcept
{
    Pieces clothes;
    if (!list || !list->is(Json::Kind::object))
        return clothes;
    for (std::size_t i = 0; i < list->keys.size(); ++i) {
        const auto& value = list->items[i];
        const auto item = read_hash(list->keys[i]);
        const auto variant = value.is(Json::Kind::string) ? read_hash(value.text) : std::nullopt;
        if (item && variant)
            clothes.add({*item, *variant});
    }
    return clothes;
}

std::optional<OutfitFile> read_outfit(std::string_view text)
{
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);
    if (text.size() > largest_named_file)
        return std::nullopt;
    const auto root = parse_json(text);
    if (!root || !root->is(Json::Kind::object))
        return std::nullopt;
    const auto* version = root->get("veyron_outfit");
    if (!version || !version->is(Json::Kind::number))
        return std::nullopt;

    OutfitFile file;
    file.name = clean_name(root->string("name"));
    file.outfit.character = read_character(root->string("character"));
    file.outfit.clothes = read_clothes(root->get("clothes"));
    if (file.outfit.character == Character::none || !file.outfit.clothes.count)
        return std::nullopt;
    return file;
}

std::string write_outfit(std::string_view name, const Outfit& outfit)
{
    std::string text = "{\n  \"veyron_outfit\": 1,\n  \"name\": \"" + std::string(name) + "\",\n  \"character\": \"" +
                       (outfit.character == Character::jason ? "jason" : "lucia") + "\",\n  \"clothes\": {";
    std::string_view separator = "\n";
    for (const auto piece : outfit.clothes.view()) {
        char line[32];
        std::snprintf(line, sizeof(line), "    \"%08X\": \"%08X\"", piece.item, piece.variant);
        text.append(separator).append(line);
        separator = ",\n";
    }
    return text + "\n  }\n}\n";
}

}
