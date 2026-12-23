#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"
#include "gameplay/player/animations/catalog/animations.hpp"

namespace veyron::pages {

static constexpr Icon kind_icons[] = {
    Icon::music, Icon::seat, Icon::lean, Icon::bed, Icon::person, Icon::cup, Icon::phone, Icon::dumbbell, Icon::broom
};
static_assert(std::size(kind_icons) == animations::kind_names.size());

static Row animation_row(const animations::Animation& animation) noexcept
{
    return {.label = animation.name, .icon = kind_icons[static_cast<int>(animation.kind)],
            .tool = Tool::play_animation, .animation = animation.scenario};
}

PageView animations_view(const Menu&) noexcept
{
    return {"Animations", 2 + static_cast<int>(animations::kind_names.size())};
}

Row animations_row(const Menu&, int index) noexcept
{
    if (index == 0)
        return {.label = "Stop animation", .icon = Icon::stop, .tool = Tool::stop_animation,
                .note = "Walking away stops it too."};
    if (index == 1)
        return {.label = "Search", .icon = Icon::search, .kind = RowKind::link,
                .target = {PageKind::animation_search}, .note = "Find an animation by name."};
    const int kind = index - 2;
    Row row{.label = animations::kind_names[kind], .icon = kind_icons[kind], .kind = RowKind::link,
            .target = {PageKind::animation_list, static_cast<std::uint8_t>(kind)}};
    format(row, "%d", static_cast<int>(animations::of(static_cast<animations::Kind>(kind)).size()));
    return row;
}

PageView animation_list_view(const Menu&, int kind) noexcept
{
    return {animations::kind_names[kind], static_cast<int>(animations::of(static_cast<animations::Kind>(kind)).size())};
}

Row animation_list_row(const Menu&, int kind, int index) noexcept
{
    auto row = animation_row(animations::of(static_cast<animations::Kind>(kind))[index]);
    switch (static_cast<animations::Kind>(kind)) {
    case animations::Kind::sit:
    case animations::Kind::lean:
    case animations::Kind::lie_down:
        row.note = "Looks best next to the right furniture.";
        break;
    default:
        row.note = "Plays until you walk or stop it.";
        break;
    }
    return row;
}

PageView animation_search_view(const Menu& menu) noexcept
{
    return {"Search", 1 + menu.animation_search.count};
}

Row animation_search_row(const Menu& menu, int index) noexcept
{
    const auto& found = menu.animation_search;
    if (index == 0)
        return search_field(found, "Try dance or sit phone");
    const auto& animation = animations::all()[found.results[static_cast<std::size_t>(index - 1)]];
    auto row = animation_row(animation);
    row.detail = animations::kind_names[static_cast<int>(animation.kind)];
    row.note = "Plays until you walk or stop it.";
    return row;
}

}
