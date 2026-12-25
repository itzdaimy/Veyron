#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row outfit_actions[] = {
    {.label = "Wear", .icon = Icon::shirt, .note = "Your face, hair and body stay the same.",
     .outfit = OutfitAction::wear},
    {.label = "Save over it", .icon = Icon::save, .note = "Replaces it with what you're wearing.",
     .outfit = OutfitAction::replace},
    {.label = "Rename", .icon = Icon::pencil, .kind = RowKind::link, .target = {PageKind::outfit_name}},
    {.label = "Delete", .icon = Icon::trash, .note = "Deletes the file too.", .outfit = OutfitAction::remove}
};

PageView outfits_view(const Menu& menu) noexcept
{
    return {"Outfits", first_outfit_row + (menu.outfits.count ? menu.outfits.count : 1)};
}

Row outfits_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return {.label = "Save this outfit", .icon = Icon::save, .note = "Clothes, shoes, hats and jewelry.",
                .outfit = OutfitAction::save};
    if (index == 1)
        return {.label = "Undo outfit change", .icon = Icon::reset, .note = "Back to what you wore before.",
                .outfit = OutfitAction::undo};
    const int number = index - first_outfit_row;
    const auto* outfit = menu.outfits.at(number);
    if (!outfit)
        return {.label = "No saved outfits yet", .icon = Icon::shirt, .kind = RowKind::info,
                .note = "Get dressed and save it."};
    return {.label = outfit->name(), .icon = Icon::shirt, .kind = RowKind::link,
            .target = {PageKind::saved_outfit, static_cast<std::uint8_t>(number)}, .detail = name_of(outfit->character)};
}

PageView saved_outfit_view(const Menu& menu, int number) noexcept
{
    const auto* outfit = menu.outfits.at(number);
    return outfit ? PageView{outfit->name(), static_cast<int>(std::size(outfit_actions))} : PageView{"Saved outfit", 1};
}

Row saved_outfit_row(const Menu& menu, int number, int index) noexcept
{
    if (!menu.outfits.at(number))
        return {.label = "This outfit is gone", .icon = Icon::blank, .kind = RowKind::info};
    auto row = outfit_actions[index];
    if (row.kind == RowKind::link)
        row.target.argument = static_cast<std::uint8_t>(number);
    return row;
}

PageView outfit_name_view(const Menu&) noexcept
{
    return {"Rename", 1};
}

Row outfit_name_row(const Menu& menu, int) noexcept
{
    const auto name = menu.outfit_name.query();
    return {.label = name.empty() ? "Type a name" : name, .icon = Icon::pencil, .kind = RowKind::field,
            .note = "Letters, digits, spaces, - and '.", .outfit = OutfitAction::rename};
}

}
