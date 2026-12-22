#include "weapons.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::game::Player;
using vise::game::Weapon;
using vise::NativeHandle;
using namespace vise::natives;

ToolResult refill_ammo(NativeInvoker game, NativeHandle ped) noexcept
{
    const auto refilled = game.try_call<bool>(WEAPON::_REFILL_AMMO_IN_CURRENT_PED_WEAPON, ped);
    if (!refilled)
        return ToolResult::unavailable;
    return *refilled ? ToolResult::ammo_refilled : ToolResult::no_ammo;
}

void WeaponEffects::update(vise::Host host, const WeaponOptions& wanted, std::uint64_t now) noexcept
{
    if (wanted == WeaponOptions{} && applied == WeaponOptions{}) {
        requested = wanted;
        return;
    }
    if (wanted == requested && now < next)
        return;
    requested = wanted;
    next = now + 250;

    const NativeInvoker game(host);
    const auto ped = Player::local(game).ped_handle();
    if (!available(game, ped))
        return;
    if (ped != shooter) {
        if (applied.damage > 1 && game.call<bool>(ENTITY::DOES_ENTITY_EXIST, shooter))
            Weapon(game).set_outgoing_damage_multiplier(shooter, 1.f);
        applied.damage = 1;
        shooter = ped;
    }
    update_damage(game, wanted.damage, now);
    update_ammo(game, wanted.ammo);
}

void WeaponEffects::update_damage(NativeInvoker game, std::uint8_t damage, std::uint64_t now) noexcept
{
    if (damage == applied.damage && (damage == 1 || now < refresh_damage))
        return;
    if (Weapon(game).set_outgoing_damage_multiplier(shooter, damage))
        applied.damage = damage;
    refresh_damage = now + 1000;
}

void WeaponEffects::update_ammo(NativeInvoker game, SpecialAmmo ammo) noexcept
{
    if (ammo == SpecialAmmo::off && applied.ammo == SpecialAmmo::off)
        return;
    const auto player = Player::local(game);
    const bool explosive = player.set_explosive_ammo_cheat(ammo == SpecialAmmo::explosive);
    const bool fire = player.set_fire_ammo_cheat(ammo == SpecialAmmo::fire);
    if (explosive && fire)
        applied.ammo = ammo;
}

}
