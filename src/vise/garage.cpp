#include "garage.hpp"

namespace veyron {

namespace {

struct Outcome {
    ToolResult result = ToolResult::none;
    int chosen = -1;
};

Outcome run(vise::Host host, Garage& garage, CarTools& tools, const Menu& menu, const Command& command)
{
    switch (command.garage) {
    case GarageAction::refresh:
        garage.refresh();
        return {};
    case GarageAction::park:
    case GarageAction::replace: {
        SavedCar car;
        if (const auto problem = look_over(host, tools, menu.enabled(Toggle::nitrous), car); problem != ToolResult::none)
            return {problem};
        if (command.garage == GarageAction::replace)
            return {garage.replace(command.choice, car)};
        Outcome outcome;
        outcome.result = garage.park(car, outcome.chosen);
        return outcome;
    }
    case GarageAction::rename: {
        Outcome outcome;
        outcome.result = garage.rename(command.choice, menu.car_name.query(), outcome.chosen);
        return outcome;
    }
    case GarageAction::remove:
        return {garage.remove(command.choice)};
    default:
        return {};
    }
}

}

void run_garage_command(vise::Host host, Garage& garage, CarTools& tools, Menu& menu, const Command& command) noexcept
{
    try {
        const auto outcome = run(host, garage, tools, menu, command);
        menu.set_garage(garage.list(), outcome.result, outcome.chosen);
        for (const auto& warning : garage.take_warnings())
            host.log(VISE_LOG_WARN, warning);
    } catch (...) {
        menu.result = ToolResult::car_failed;
        host.log(VISE_LOG_WARN, "Veyron: a garage action failed");
    }
}

}
