#include "outfits.hpp"

namespace veyron {

namespace {

struct Outcome {
    ToolResult result = ToolResult::none;
    int chosen = -1;
};

Outcome run(vise::Host host, Closet& closet, Tailor& tailor, const Menu& menu, const Command& command, std::uint64_t now)
{
    Outcome outcome;
    switch (command.outfit) {
    case OutfitAction::refresh:
        closet.refresh();
        break;
    case OutfitAction::save:
    case OutfitAction::replace: {
        Outfit outfit;
        outcome.result = tailor.measure(host, outfit);
        if (outcome.result != ToolResult::none)
            break;
        outcome.result = command.outfit == OutfitAction::replace ? closet.replace(command.choice, outfit)
                                                                 : closet.save(outfit, outcome.chosen);
        break;
    }
    case OutfitAction::wear: {
        const auto* outfit = closet.outfit(command.choice);
        outcome.result = outfit ? tailor.wear(host, *outfit, now) : ToolResult::outfit_failed;
        break;
    }
    case OutfitAction::undo:
        outcome.result = tailor.undo(host, now);
        break;
    case OutfitAction::rename:
        outcome.result = closet.rename(command.choice, menu.outfit_name.query(), outcome.chosen);
        break;
    case OutfitAction::remove:
        outcome.result = closet.remove(command.choice);
        break;
    default:
        break;
    }
    return outcome;
}

}

void run_outfit_command(vise::Host host, Closet& closet, Tailor& tailor, Menu& menu, const Command& command,
                        std::uint64_t now) noexcept
{
    try {
        const auto outcome = run(host, closet, tailor, menu, command, now);
        menu.set_outfits(closet.list(), outcome.result, outcome.chosen);
        for (const auto& warning : closet.take_warnings())
            host.log(VISE_LOG_WARN, warning);
    } catch (...) {
        menu.result = ToolResult::outfit_failed;
        host.log(VISE_LOG_WARN, "Veyron: an outfit action failed");
    }
}

}
