#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"
#include "gameplay/vehicle/customize/names/parts.hpp"

namespace veyron::pages {

static constexpr int group_count = static_cast<int>(parts::group_names.size());

static Icon group_icon(parts::Group group) noexcept
{
    switch (group) {
    case parts::Group::performance: return Icon::engine;
    case parts::Group::body: return Icon::car;
    case parts::Group::wheels: return Icon::wheel;
    case parts::Group::lights: return Icon::headlight;
    case parts::Group::interior: return Icon::seats;
    case parts::Group::stickers: return Icon::sticker;
    case parts::Group::police: return Icon::siren;
    }
    return Icon::car;
}

PageView parts_view(const Menu&) noexcept
{
    return {"Parts", group_count + 2};
}

Row parts_row(const Menu& menu, int index) noexcept
{
    if (index == 0)
        return {.label = "Full upgrade", .icon = Icon::rocket, .tool = Tool::full_upgrade,
                .note = "Fits the best engine, brakes and suspension."};
    if (index > group_count)
        return {.label = "Back to stock", .icon = Icon::reset, .tool = Tool::back_to_stock,
                .note = "Puts back the parts your car came with."};
    const auto group = static_cast<parts::Group>(index - 1);
    Row row{.label = parts::group_names[static_cast<std::size_t>(index - 1)], .icon = group_icon(group),
            .kind = RowKind::link, .target = {PageKind::part_group, static_cast<std::uint8_t>(index - 1)},
            .note = "Only shows what fits your car."};
    if (menu.shelf.in_car)
        format(row, "%d", menu.shelf.in_group(group));
    return row;
}

PageView part_group_view(const Menu& menu, int group) noexcept
{
    const int slots = menu.shelf.in_group(static_cast<parts::Group>(group));
    return {parts::group_names[static_cast<std::size_t>(group)], slots ? slots : 1};
}

Row part_group_row(const Menu& menu, int group, int index) noexcept
{
    const auto kind = static_cast<parts::Group>(group);
    const auto* entry = menu.shelf.at(kind, index);
    if (!entry)
        return {.label = menu.shelf.in_car ? "Nothing here for this car" : "Get in a car first",
                .icon = group_icon(kind), .kind = RowKind::info};
    Row row{.label = parts::slots()[entry->slot].name, .icon = group_icon(kind), .kind = RowKind::link,
            .target = {PageKind::part_slot, entry->slot}};
    format(row, entry->choices == 1 ? "%d part" : "%d parts", static_cast<int>(entry->choices));
    return row;
}

PageView part_slot_view(const Menu& menu, int slot) noexcept
{
    const auto known = parts::slots();
    const bool loaded = menu.shelf.open == slot;
    return {slot < static_cast<int>(known.size()) ? known[static_cast<std::size_t>(slot)].name : "Parts",
            1 + (loaded ? menu.shelf.choices.count : 0)};
}

Row part_slot_row(const Menu& menu, int slot, int index) noexcept
{
    const auto& entry = parts::slots()[static_cast<std::size_t>(slot)];
    Row row{.label = "Factory", .icon = index ? group_icon(entry.group) : Icon::reset, .tool = Tool::fit_part,
            .slot = static_cast<std::uint8_t>(slot), .note = index ? "" : "Puts back what your car came with."};
    if (!index)
        return row;
    row.part = menu.shelf.choices.items[static_cast<std::size_t>(index - 1)];
    const auto name = parts::name_of(row.part);
    row.label = name.label.empty() ? entry.name : name.label;
    row.number = name.label.empty() ? static_cast<std::uint16_t>(index) : name.number;
    if (row.part == menu.shelf.fitted)
        format(row, "On");
    return row;
}

}
