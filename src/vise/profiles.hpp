#pragma once

#include "menu/menu.hpp"
#include "settings/profiles/library.hpp"

#include <vise.hpp>

namespace veyron {

void run_profile_command(vise::Host host, ProfileLibrary& library, Menu& menu, const Command& command) noexcept;

}
