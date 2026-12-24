#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static void show_color(Row& row, const PaintJob& paint, std::size_t layer) noexcept
{
    const auto color = paint.car.colors[layer];
    if (!paint.car.known[layer])
        format(row, "-");
    else if (const int named = find_color(color); named >= 0)
        format(row, "%s", named_colors[static_cast<std::size_t>(named)].name.data());
    else
        format(row, "#%02X%02X%02X", color.red, color.green, color.blue);
}

static Row color_row(const Menu& menu, std::size_t layer) noexcept
{
    static constexpr std::string_view notes[] = {
        "Goes on your car right away.", "Often the roof, stripes or trim.", "Only on cars that have a third color."
    };
    Row row{.label = layer_names[layer], .icon = Icon::spray, .kind = RowKind::choice, .tool = Tool::set_paint,
            .paint = static_cast<PaintControl>(static_cast<int>(PaintControl::primary) + layer), .note = notes[layer]};
    show_color(row, menu.paint, layer);
    return row;
}

PageView paint_view(const Menu&) noexcept
{
    return {"Paint", static_cast<int>(layer_names.size()) + 2};
}

Row paint_row(const Menu& menu, int index) noexcept
{
    if (index < static_cast<int>(layer_names.size()))
        return color_row(menu, static_cast<std::size_t>(index));
    if (index == static_cast<int>(layer_names.size()))
        return {.label = "Mix a color", .icon = Icon::palette, .kind = RowKind::link, .target = {PageKind::mix},
                .note = "Any color. The closest game paint is used."};
    return {.label = "Original paint", .icon = Icon::reset, .tool = Tool::original_paint,
            .note = "Puts back what your car came with."};
}

PageView mix_view(const Menu&) noexcept
{
    return {"Mix a color", 4};
}

Row mix_row(const Menu& menu, int index) noexcept
{
    const auto layer = static_cast<std::size_t>(menu.paint.layer);
    if (index == 0) {
        Row row{.label = "Color", .icon = Icon::spray, .kind = RowKind::choice, .setting = Setting::mix_layer,
                .note = "Which color you are mixing."};
        format(row, "%s", layer_names[layer].data());
        return row;
    }
    static constexpr std::string_view labels[] = {"Red", "Green", "Blue"};
    const auto color = menu.paint.car.colors[layer];
    const std::uint8_t amounts[] = {color.red, color.green, color.blue};
    Row row{.label = labels[index - 1], .icon = Icon::palette, .kind = RowKind::choice, .tool = Tool::set_paint,
            .paint = static_cast<PaintControl>(static_cast<int>(PaintControl::red) + index - 1),
            .note = "0 to 255. Goes on your car right away."};
    format(row, "%d", amounts[index - 1]);
    return row;
}

}
