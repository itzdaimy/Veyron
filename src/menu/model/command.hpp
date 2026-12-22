#pragma once

#include "gameplay/player/money/accounts.hpp"
#include "gameplay/result.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"

#include <cstdint>

namespace veyron {

struct Command {
    enum class Kind : std::uint8_t { none, close, tool, spawn, money, update, cancel_update };

    Kind kind = Kind::none;
    Tool tool = Tool::none;
    int choice = 0;
    std::uint16_t vehicle = catalog::no_vehicle;
    money::Account account = money::Account::wallet;
    std::int64_t dollars = 0;
};

}
