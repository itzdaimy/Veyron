#pragma once

#include "menu/menu.hpp"
#include "settings/locations/atlas.hpp"

#include <vise.hpp>

namespace veyron {

void run_location_command(vise::Host host, Atlas& atlas, Menu& menu, const Command& command) noexcept;

}
