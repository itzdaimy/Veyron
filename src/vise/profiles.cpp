#include "profiles.hpp"
#include "platform/platform.hpp"

namespace veyron {

namespace {

struct Outcome {
    ToolResult result = ToolResult::none;
    int saved = -1;
};

std::string_view without_wrapping(std::string_view text) noexcept
{
    const auto first = text.find('{');
    const auto last = text.rfind('}');
    if (first == std::string_view::npos || last == std::string_view::npos || last < first)
        return {};
    return text.substr(first, last - first + 1);
}

Outcome add_copied(ProfileLibrary& library)
{
    const auto text = clipboard_text();
    if (!text)
        return {ToolResult::clipboard_busy};
    const auto profile = read_profile(without_wrapping(*text));
    if (!profile)
        return {ToolResult::no_profile_copied};
    Outcome outcome;
    outcome.result = library.add(profile->name(), profile->setup, outcome.saved);
    if (outcome.result == ToolResult::profile_saved)
        outcome.result = ToolResult::profile_added;
    return outcome;
}

Outcome run(ProfileLibrary& library, const Menu& menu, const Command& command)
{
    switch (command.profile) {
    case ProfileAction::refresh:
        library.refresh();
        return {};
    case ProfileAction::save_new: {
        Outcome outcome;
        outcome.result = library.add(menu.profile_name.query(), setup_of(menu.preferences), outcome.saved);
        return outcome;
    }
    case ProfileAction::add_copied:
        return add_copied(library);
    case ProfileAction::open_folder:
        return {open_folder(library.folder()) ? ToolResult::folder_opened : ToolResult::folder_failed};
    case ProfileAction::overwrite:
        return {library.overwrite(command.choice, setup_of(menu.preferences))};
    case ProfileAction::show_file:
        return {show_file(library.file(command.choice)) ? ToolResult::folder_opened : ToolResult::folder_failed};
    case ProfileAction::copy_text: {
        const auto* profile = library.list().at(command.choice);
        if (!profile)
            return {ToolResult::profile_failed};
        return {copy_text(write_profile(*profile)) ? ToolResult::profile_copied : ToolResult::clipboard_busy};
    }
    case ProfileAction::remove:
        return {library.remove(command.choice)};
    default:
        return {};
    }
}

}

void run_profile_command(vise::Host host, ProfileLibrary& library, Menu& menu, const Command& command) noexcept
{
    try {
        const auto outcome = run(library, menu, command);
        menu.set_profiles(library.list(), outcome.result, outcome.saved);
        for (const auto& warning : library.take_warnings())
            host.log(VISE_LOG_WARN, warning);
    } catch (...) {
        menu.result = ToolResult::profile_failed;
        host.log(VISE_LOG_WARN, "Veyron: a profile action failed");
    }
}

}
