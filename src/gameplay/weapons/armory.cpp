#include "armory.hpp"
#include "ammo.hpp"
#include "gameplay/natives.hpp"
#include "gameplay/player/health.hpp"
#include "gameplay/player/player.hpp"

#include <algorithm>
#include <optional>
#include <span>

namespace veyron {

using arsenal::Place;
using vise::game::NativeInvoker;
using vise::NativeHandle;
using namespace vise::natives;

static constexpr std::int32_t only_if_room = 0;
static constexpr std::int32_t swap_and_remove = 2;
static constexpr std::uint8_t most_removals = 8;

static std::span<const std::int32_t> carry_classes(Place place) noexcept
{
    static constexpr std::int32_t long_guns[] = {3, 2};
    static constexpr std::int32_t handguns[] = {2, 3};
    static constexpr std::int32_t melee[] = {1};
    switch (place) {
    case Place::long_gun: return long_guns;
    case Place::handgun: return handguns;
    case Place::melee: return melee;
    default: return {};
    }
}

static Place place(std::uint32_t hash) noexcept
{
    const auto* weapon = arsenal::find(hash);
    return weapon ? arsenal::place_of(weapon->kind) : Place::thrown;
}

static std::optional<Place> crowded_place(const Loadout& carried, const Loadout& wanted) noexcept
{
    for (const auto weapon : carried) {
        const auto spot = place(weapon);
        if (spot != Place::thrown && wanted.uses(spot) && !wanted.contains(weapon))
            return spot;
    }
    return std::nullopt;
}

bool Armory::resolve(vise::Host host) noexcept
{
    if (!give_native) {
        std::uint64_t hash = 0;
        if (host.resolve_native_name("VISE::_GIVE_ITEM_TO_PED", &hash) == VISE_OK)
            give_native = hash;
    }
    return give_native != 0;
}

unsigned Armory::progress() const noexcept
{
    if (!busy())
        return 0;
    const unsigned steps = queue.count ? queue.count : wanted.count;
    return phase == Phase::clearing || !steps ? 5 : 5 + 90u * current / steps;
}

ToolResult Armory::give(vise::Host host, std::uint32_t weapon, std::uint64_t now) noexcept
{
    return arsenal::find(weapon) ? begin(host, {weapon}, true, now) : ToolResult::weapon_refused;
}

ToolResult Armory::equip(vise::Host host, const Loadout& loadout, std::uint64_t now) noexcept
{
    return loadout.empty() ? ToolResult::loadout_empty : begin(host, loadout, false, now);
}

ToolResult Armory::begin(vise::Host host, const Loadout& weapons, bool one, std::uint64_t now) noexcept
{
    if (busy())
        return ToolResult::fetching;
    NativeHandle player;
    if (const auto result = check_player(host, player); result != ToolResult::none)
        return result;
    if (!resolve(host))
        return ToolResult::needs_newer_vise;

    const NativeInvoker game(host);
    ped = player;
    wanted = weapons;
    single = one;
    queue = {};
    current = received = attempt = removals = 0;
    before = one ? Loadout{} : carried_weapons(game, ped);
    held = 0;
    if (!one && crowded_place(before, wanted))
        enter(Phase::clearing, now);
    else
        start_delivery(game, now);
    return ToolResult::fetching;
}

void Armory::enter(Phase next, std::uint64_t until) noexcept
{
    phase = next;
    deadline = until;
    asked = false;
    next_request = 0;
}

ToolResult Armory::update(vise::Host host, std::uint64_t now) noexcept
{
    if (!busy())
        return ToolResult::none;
    NativeHandle player;
    auto result = check_player(host, player);
    if (result == ToolResult::none && player != ped)
        result = ToolResult::no_player;
    if (result != ToolResult::none) {
        phase = Phase::idle;
        return result;
    }

    const NativeInvoker game(host);
    switch (phase) {
    case Phase::clearing:
        clear(game, now);
        break;
    case Phase::fitting:
    case Phase::swapping:
        deliver(game, now);
        break;
    case Phase::settling:
        if (now >= deadline)
            return finish(game);
        break;
    default:
        break;
    }
    return ToolResult::none;
}

void Armory::clear(NativeInvoker game, std::uint64_t now) noexcept
{
    const auto carried = carried_weapons(game, ped);
    if (asked && carried.count < held) {
        asked = false;
        attempt = 0;
    } else if (asked && now >= deadline) {
        asked = false;
        ++attempt;
    }
    if (asked)
        return;

    const auto spot = crowded_place(carried, wanted);
    const auto classes = spot ? carry_classes(*spot) : std::span<const std::int32_t>{};
    if (attempt >= classes.size() || removals == most_removals) {
        start_delivery(game, now);
        return;
    }
    game.invoke_void(WEAPON::_REMOVE_PED_WEAPONS_OF_TYPE, ped, classes[attempt], std::uint64_t{0});
    held = carried.count;
    deadline = now + remove_timeout;
    asked = true;
    ++removals;
}

void Armory::start_delivery(NativeInvoker game, std::uint64_t now) noexcept
{
    queue = wanted;
    for (const auto weapon : before) {
        if (!wanted.uses(place(weapon)) && !carrying(game, ped, weapon))
            queue.add(weapon);
    }
    enter(Phase::fitting, now + fit_timeout);
}

void Armory::next_item(std::uint64_t now) noexcept
{
    if (++current < queue.count)
        enter(Phase::fitting, now + fit_timeout);
    else
        enter(Phase::settling, now + settle_time);
}

void Armory::deliver(NativeInvoker game, std::uint64_t now) noexcept
{
    const auto weapon = queue.weapons[current];
    if (carrying(game, ped, weapon)) {
        if (current < wanted.count)
            ++received;
        next_item(now);
        return;
    }
    if (now >= deadline) {
        if (phase == Phase::swapping) {
            next_item(now);
            return;
        }
        enter(Phase::swapping, now + swap_timeout);
    }
    if (!asked && now >= next_request) {
        const auto fit = phase == Phase::swapping ? swap_and_remove : only_if_room;
        asked = read_int(game, give_native, ped, weapon, std::int32_t{1}, fit) == 1;
        next_request = now + retry_time;
    }
}

ToolResult Armory::finish(NativeInvoker game) noexcept
{
    phase = Phase::idle;
    for (const auto weapon : queue) {
        if (carrying(game, ped, weapon))
            fill_ammo(game, ped, weapon);
    }

    std::uint32_t in_hand = 0;
    for (const auto spot : {Place::long_gun, Place::handgun, Place::melee}) {
        for (const auto weapon : wanted) {
            if (!in_hand && place(weapon) == spot && carrying(game, ped, weapon))
                in_hand = weapon;
        }
    }
    if (in_hand)
        vise::game::Weapon(game).equip(ped, in_hand);
    if (!received)
        return ToolResult::weapon_refused;
    if (single)
        return ToolResult::weapon_ready;
    refill_armor(game, ped);
    return received == wanted.count ? ToolResult::loadout_ready : ToolResult::loadout_partial;
}

}
