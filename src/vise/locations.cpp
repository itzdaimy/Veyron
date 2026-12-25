#include "locations.hpp"

namespace veyron {

static ToolResult run(vise::Host host, Atlas& atlas, const Menu& menu, const Command& command, int& chosen)
{
    switch (command.location) {
    case LocationAction::save:
    case LocationAction::move_here: {
        SavedSpot spot;
        if (const auto problem = stand_here(host, spot); problem != ToolResult::none)
            return problem;
        return command.location == LocationAction::save ? atlas.save(spot, chosen)
                                                        : atlas.replace(command.choice, spot);
    }
    case LocationAction::rename:
        return atlas.rename(command.choice, menu.location_name.query(), chosen);
    case LocationAction::remove:
        return atlas.remove(command.choice);
    default:
        atlas.refresh();
        return ToolResult::none;
    }
}

void run_location_command(vise::Host host, Atlas& atlas, Menu& menu, const Command& command) noexcept
{
    try {
        int chosen = -1;
        const auto result = run(host, atlas, menu, command, chosen);
        menu.set_locations(atlas.list(), result, chosen);
        for (const auto& warning : atlas.take_warnings())
            host.log(VISE_LOG_WARN, warning);
    } catch (...) {
        menu.result = ToolResult::location_failed;
        host.log(VISE_LOG_WARN, "Veyron: a location action failed");
    }
}

}
