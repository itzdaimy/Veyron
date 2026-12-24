#include "toggles.hpp"
#include "gameplay/natives.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::int32_t default_max_wanted = 5;

static bool protect(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    const bool applied = vise::game::Entity(game, ped).set_invincible(on);
    if (!on) {
        game.invoke_void(PLAYER::SET_PLAYER_INVINCIBLE, std::int32_t{0}, false);
        game.invoke_void(PED::SET_PED_USING_ACTION_MODE, ped, false, std::int32_t{-1});
    }
    return applied;
}

static bool tireless(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    return vise::game::Ped(game, ped).set_infinite_stamina(on);
}

static bool hide(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    const vise::game::Entity entity(game, ped);
    return on ? entity.set_alpha(0) : entity.reset_alpha();
}

static bool stay_upright(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    constexpr std::int32_t blocks_dead_peds = 1 << 12;
    constexpr std::int32_t every_cause = 0x3FFFF & ~blocks_dead_peds;
    const bool falls = game.invoke_void(PED::SET_PED_CAN_RAGDOLL, ped, !on);
    const bool bumps = game.invoke_void(PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT, ped, !on);
    return game.invoke_void(on ? PED::SET_RAGDOLL_BLOCKING_FLAGS : PED::CLEAR_RAGDOLL_BLOCKING_FLAGS, ped, every_cause) &&
           falls && bumps;
}

static bool ignored_by_cops(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    return game.invoke_void(PLAYER::SET_POLICE_IGNORE_PLAYER, ped, on);
}

static bool ignored_by_everyone(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    return game.invoke_void(PLAYER::SET_EVERYONE_IGNORE_PLAYER, ped, on);
}

static bool unpunished(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    const bool ignored = game.invoke_void(LAW::_SET_WANTED_ACTION_IGNORED_FOR_PED, ped, on);
    return game.invoke_void(LAW::_SUPPRESS_WITNESS_REPORTS_FOR_PED, ped, on) && ignored;
}

static bool endless_ammo(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    return vise::game::Weapon(game).set_infinite_ammo_all(ped, on);
}

static bool full_clip(NativeInvoker game, NativeHandle ped, bool on) noexcept
{
    return vise::game::Weapon(game).set_infinite_ammo_clip(ped, on);
}

struct PedSwitch {
    Toggle toggle;
    bool (*set)(NativeInvoker game, NativeHandle ped, bool on) noexcept;
};

static constexpr PedSwitch switches[] = {
    {Toggle::god_mode, protect},
    {Toggle::infinite_stamina, tireless},
    {Toggle::invisible, hide},
    {Toggle::no_ragdoll, stay_upright},
    {Toggle::cops_ignore, ignored_by_cops},
    {Toggle::everyone_ignore, ignored_by_everyone},
    {Toggle::no_crimes, unpunished},
    {Toggle::infinite_ammo, endless_ammo},
    {Toggle::no_reload, full_clip}
};

static void refill_focus(NativeInvoker game, NativeHandle ped) noexcept
{
    constexpr std::int32_t slot = 0;
    if (read_int(game, PLAYER::IS_SPECIAL_ABILITY_ENABLED, ped, slot).value_or(0) == 0)
        return;
    const auto meter = read_float(game, PLAYER::_GET_PLAYER_SPECIAL_ABILITY_METER, ped, slot);
    if (meter && *meter < 99.9f)
        game.invoke_void(PLAYER::_CHANGE_PED_SPECIAL_ABILITY_METER, ped, slot, 100.f, true, false);
}

void PlayerToggles::update(NativeInvoker game, NativeHandle current, ToggleSet wanted) noexcept
{
    if (ped.valid() && ped != current) {
        const bool exists = game.call<bool>(ENTITY::DOES_ENTITY_EXIST, ped);
        for (const auto& [toggle, set] : switches) {
            if (exists && (active & bit(toggle)))
                set(game, ped, false);
            active &= ~bit(toggle);
        }
    }
    ped = current;

    for (const auto& [toggle, set] : switches) {
        const auto flag = bit(toggle);
        if (wanted & flag) {
            if (set(game, current, true))
                active |= flag;
        } else if (active & flag) {
            set(game, current, false);
            active &= ~flag;
        }
    }
    update_wanted_cap(game, (wanted & bit(Toggle::never_wanted)) != 0);
    if (wanted & bit(Toggle::infinite_focus))
        refill_focus(game, current);
    if (wanted & bit(Toggle::infinite_breath))
        game.invoke_void(PLAYER::_PLAYER_SET_BREATH_PERCENT_REMAINING, false, 100.f);
}

void PlayerToggles::hold(NativeInvoker game) noexcept
{
    if (!(active & (bit(Toggle::no_ragdoll) | bit(Toggle::no_crimes))) ||
        !game.call<bool>(ENTITY::DOES_ENTITY_EXIST, ped))
        return;
    if (active & bit(Toggle::no_ragdoll))
        stay_upright(game, ped, true);
    if (active & bit(Toggle::no_crimes))
        unpunished(game, ped, true);
}

void PlayerToggles::update_wanted_cap(NativeInvoker game, bool on) noexcept
{
    const auto never = bit(Toggle::never_wanted);
    if (on) {
        if (!(active & never)) {
            const auto cap = read_int(game, PLAYER::GET_MAX_WANTED_LEVEL);
            max_wanted = cap && *cap > 0 && *cap <= vise::game::Player::kMaxWantedLevel
                ? *cap : default_max_wanted;
        }
        if (game.invoke_void(PLAYER::SET_MAX_WANTED_LEVEL, std::int32_t{0}))
            active |= never;
        const auto stars = read_int(game, PLAYER::GET_PLAYER_WANTED_LEVEL, ped);
        if (stars && *stars > 0)
            game.invoke_void(PLAYER::CLEAR_PLAYER_WANTED_LEVEL, ped);
    } else if (active & never) {
        game.invoke_void(PLAYER::SET_MAX_WANTED_LEVEL, max_wanted);
        active &= ~never;
    }
}

}
