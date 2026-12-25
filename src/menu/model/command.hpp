#pragma once

#include "row.hpp"
#include "gameplay/player/money/accounts.hpp"
#include "gameplay/result.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"

#include <cstdint>

namespace veyron {

struct Command {
    enum class Kind : std::uint8_t {
        none, close, tool, spawn, money, profile, garage, outfit, location, update, cancel_update, copy_link
    };

    Kind kind = Kind::none;
    Tool tool = Tool::none;
    int choice = 0;
    std::uint16_t vehicle = catalog::no_vehicle;
    money::Account account = money::Account::wallet;
    std::int64_t dollars = 0;
    std::uint32_t weapon = 0;
    std::uint32_t animation = 0;
    std::uint8_t slot = 0;
    std::uint32_t part = 0;
    ProfileAction profile = ProfileAction::none;
    GarageAction garage = GarageAction::none;
    OutfitAction outfit = OutfitAction::none;
    LocationAction location = LocationAction::none;
};

}
