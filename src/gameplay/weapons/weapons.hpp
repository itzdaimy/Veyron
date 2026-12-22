#pragma once

#include "gameplay/result.hpp"
#include "options.hpp"

#include <cstdint>

#include <vise_game.hpp>

namespace veyron {

ToolResult refill_ammo(vise::game::NativeInvoker game, vise::NativeHandle ped) noexcept;

class WeaponEffects {
public:
    void update(vise::Host host, const WeaponOptions& wanted, std::uint64_t now) noexcept;

private:
    void update_damage(vise::game::NativeInvoker game, std::uint8_t damage, std::uint64_t now) noexcept;
    void update_ammo(vise::game::NativeInvoker game, SpecialAmmo ammo) noexcept;

    WeaponOptions requested;
    WeaponOptions applied;
    vise::NativeHandle shooter{};
    std::uint64_t next = 0;
    std::uint64_t refresh_damage = 0;
};

}
