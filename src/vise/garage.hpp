#pragma once

#include "gameplay/vehicle/garage/saved/valet.hpp"
#include "menu/menu.hpp"
#include "settings/garage/garage.hpp"

#include <vise.hpp>

namespace veyron {

void run_garage_command(vise::Host host, Garage& garage, CarTools& tools, Menu& menu, const Command& command) noexcept;

}
