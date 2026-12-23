#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr Row actions[] = {
    {.label = "Everything off", .icon = Icon::reset, .tool = Tool::everything_off,
     .note = "Turns off every toggle and resets speeds."},
    {.label = "Save as new", .icon = Icon::save, .kind = RowKind::link, .target = {PageKind::profile_name},
     .note = "Keeps your current setup under a name."},
    {.label = "Add from clipboard", .icon = Icon::plus, .note = "Copy the text of a shared profile first.",
     .profile = ProfileAction::add_copied},
    {.label = "Open folder", .icon = Icon::folder, .note = "Put shared .json files here.",
     .profile = ProfileAction::open_folder}
};
static_assert(std::size(actions) == first_profile_row);

static constexpr Row profile_actions[] = {
    {.label = "Load", .icon = Icon::play, .note = "Replaces your whole setup.", .profile = ProfileAction::load},
    {.label = "Save over it", .icon = Icon::save, .note = "Replaces it with your current setup.",
     .profile = ProfileAction::overwrite},
    {.label = "Show file", .icon = Icon::folder, .note = "Opens the folder so you can send the file.",
     .profile = ProfileAction::show_file},
    {.label = "Copy as text", .icon = Icon::copy, .note = "Paste it in a chat to share it.",
     .profile = ProfileAction::copy_text},
    {.label = "Delete", .icon = Icon::trash, .note = "Deletes the file too.", .profile = ProfileAction::remove}
};

PageView profiles_view(const Menu& menu) noexcept
{
    return {"Profiles", first_profile_row + menu.profiles.count};
}

Row profiles_row(const Menu& menu, int index) noexcept
{
    if (index < first_profile_row)
        return actions[index];
    const int number = index - first_profile_row;
    const auto& profile = *menu.profiles.at(number);
    Row row{.label = profile.name(), .icon = Icon::sliders, .kind = RowKind::link,
            .target = {PageKind::profile, static_cast<std::uint8_t>(number)}};
    if (profile.setup == setup_of(menu.preferences))
        format(row, "Active");
    return row;
}

PageView profile_view(const Menu& menu, int number) noexcept
{
    const auto* profile = menu.profiles.at(number);
    return profile ? PageView{profile->name(), static_cast<int>(std::size(profile_actions))} : PageView{"Profile", 1};
}

Row profile_row(const Menu& menu, int number, int index) noexcept
{
    if (!menu.profiles.at(number))
        return {.label = "This profile is gone", .icon = Icon::blank, .kind = RowKind::info};
    return profile_actions[index];
}

PageView profile_name_view(const Menu&) noexcept
{
    return {"Save as new", 1};
}

Row profile_name_row(const Menu& menu, int) noexcept
{
    const auto name = menu.profile_name.query();
    return {.label = name.empty() ? "Type a name" : name, .icon = Icon::save, .kind = RowKind::field,
            .note = "Without a name it becomes Profile 1, 2, 3.", .profile = ProfileAction::save_new};
}

}
