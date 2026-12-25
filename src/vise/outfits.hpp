#pragma once

#include "gameplay/player/outfits/tailor.hpp"
#include "menu/menu.hpp"
#include "settings/outfits/closet.hpp"

#include <vise.hpp>

namespace veyron {

void run_outfit_command(vise::Host host, Closet& closet, Tailor& tailor, Menu& menu, const Command& command,
                        std::uint64_t now) noexcept;

}
