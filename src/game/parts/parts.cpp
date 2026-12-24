#include "parts.hpp"
#include "game/memory/image.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>

namespace veyron {

using vise::NativeHandle;

namespace {

constexpr memory::Opening openings[] = {
    {0x00D35050, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x76, 0x22, 0x70, 0xFF, 0x48, 0x85, 0xC0, 0x74, 0x1E, 0x48}},
    {0x04E681D0, {0xB8, 0x11, 0x05, 0x00, 0x00, 0x48, 0x8D, 0x15, 0xD4, 0x71, 0xD5, 0x05, 0xC4, 0xE2, 0x78, 0xF7}},
    {0x01244DC0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48}},
    {0x03816DB0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x38}},
    {0x03817190, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x48}},
    {0x04D9C130, {0xE9, 0x1B, 0x00, 0x00, 0x00, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC}}
};
constexpr std::uint32_t catalog_offset = 0x0AB83EB8;
constexpr std::uint32_t items_offset = 0x0AB83EC0;

constexpr std::uintptr_t vehicle_id = 0x9C;
constexpr std::uintptr_t catalog_count = 0x14;
constexpr std::uintptr_t catalog_entries = 0x18;
constexpr std::uint32_t largest_catalog = 262144;
constexpr std::uint32_t entries_per_scan = 4096;

constexpr std::uintptr_t item_meta = 0x10;
constexpr std::uintptr_t item_kind = 0x19;
constexpr std::uintptr_t item_hash = 0x20;
constexpr std::uintptr_t item_trait_total = 0x2C;
constexpr std::uintptr_t item_traits = 0x50;
constexpr std::uintptr_t item_first_trait = 0x70;
constexpr std::uintptr_t item_trait_offset = 0x71;
constexpr std::uintptr_t meta_slot = 0x0C;
constexpr std::uint8_t car_part = 1;
constexpr std::uint32_t paint_trait = 3;
constexpr std::uint32_t most_traits = 64;

enum class Access : std::uint8_t { done, missing, fault };

template <typename Function>
void connect(Function& function, std::uintptr_t base, const memory::Opening& opening) noexcept
{
    function = reinterpret_cast<Function>(base + opening.offset);
}

template <typename Value>
Value value_at(std::uintptr_t address)
{
    return *reinterpret_cast<const volatile Value*>(address);
}

std::uint32_t find_id(const PartFunctions& game, const NativeHandle& car)
{
    alignas(16) const NativeHandle handle = car;
    const auto vehicle = game.vehicle(&handle);
    const auto id = vehicle ? value_at<std::uint32_t>(vehicle + vehicle_id) : 0;
    return id && game.component(id) ? id : 0;
}

Access guarded_fitted(const PartFunctions& game, const NativeHandle& car, std::uint32_t slot,
                      std::uint32_t& part) noexcept
{
    __try {
        const auto id = find_id(game, car);
        if (!id)
            return Access::missing;
        game.fitted(&part, id, slot);
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

Access guarded_list(const PartFunctions& game, const NativeHandle& car, std::uint32_t slot, HashList& found) noexcept
{
    __try {
        const auto id = find_id(game, car);
        if (!id)
            return Access::missing;
        GameList list;
        if (slot)
            game.parts(id, slot, &list);
        else
            game.slots(id, &list);
        const auto count = list.items ? std::min<std::uint32_t>(list.count, HashList::capacity) : 0;
        for (std::uint32_t i = 0; i < count; ++i)
            found.items[i] = list.items[i];
        found.count = static_cast<std::uint16_t>(count);
        if (list.items)
            game.release(list.items);
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

bool holds_paint(std::uint32_t slot) noexcept
{
    return slot == primary_slot || slot == secondary_slot || slot == third_slot || slot == other_secondary_slot;
}

bool is_paint(std::uintptr_t item)
{
    const auto meta = value_at<std::uintptr_t>(item + item_meta);
    if (meta && holds_paint(value_at<std::uint32_t>(meta + meta_slot)))
        return true;
    const auto traits = value_at<std::uintptr_t>(item + item_traits);
    const std::uint32_t total = value_at<std::uint32_t>(item + item_trait_total);
    const std::uint32_t first = value_at<std::uint8_t>(item + item_first_trait);
    if (!traits || total <= first || total - first > most_traits)
        return false;
    const auto ids = traits + std::uintptr_t{value_at<std::uint8_t>(item + item_trait_offset)} * sizeof(std::uint32_t);
    for (std::uint32_t i = 0; i < total - first; ++i) {
        if (value_at<std::uint32_t>(ids + i * sizeof(std::uint32_t)) == paint_trait)
            return true;
    }
    return false;
}

Access guarded_scan(const PartFunctions& game, PaintScan& scan, HashList& found) noexcept
{
    __try {
        const auto catalog = value_at<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(game.catalog));
        const auto items = value_at<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(game.items));
        const auto entries = catalog ? value_at<std::uintptr_t>(catalog + catalog_entries) : 0;
        const auto total = catalog ? value_at<std::uint32_t>(catalog + catalog_count) : 0;
        if (!items || !entries || !total || total > largest_catalog)
            return Access::missing;
        scan.total = total;
        const auto end = std::min(total, scan.next + entries_per_scan);
        for (; scan.next < end && found.count < HashList::capacity; ++scan.next) {
            const auto offset = value_at<std::uint32_t>(entries + std::uintptr_t{scan.next} * sizeof(std::uint32_t));
            if (!offset)
                continue;
            const auto item = items + offset;
            const auto hash = value_at<std::uint32_t>(item + item_hash);
            if (hash && value_at<std::uint8_t>(item + item_kind) == car_part && is_paint(item))
                found.add(hash);
        }
        return Access::done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Access::fault;
    }
}

}

void CarParts::find_functions(vise::Host host) noexcept
{
    current = State::unknown_build;
    const auto image = memory::known_image(host);
    if (!image || !image->base_address) {
        host.log(VISE_LOG_WARN, "Veyron: paint and parts are off, this game image is not the known 1.0.2.1");
        return;
    }
    const auto base = static_cast<std::uintptr_t>(image->base_address);
    if (const auto* changed = memory::first_difference(base, openings)) {
        char message[96];
        std::snprintf(message, sizeof(message), "Veyron: paint and parts are off, the game code at 0x%08X is different",
                      changed->offset);
        host.log(VISE_LOG_WARN, message);
        return;
    }
    connect(functions.vehicle, base, openings[0]);
    connect(functions.component, base, openings[1]);
    connect(functions.fitted, base, openings[2]);
    connect(functions.slots, base, openings[3]);
    connect(functions.parts, base, openings[4]);
    connect(functions.release, base, openings[5]);
    functions.catalog = reinterpret_cast<const std::uintptr_t*>(base + catalog_offset);
    functions.items = reinterpret_cast<const std::uintptr_t*>(base + items_offset);
    current = State::ready;
}

void CarParts::give_up(vise::Host host) noexcept
{
    current = State::faulted;
    host.log(VISE_LOG_WARN, "Veyron: a car part call failed, paint and parts are off for this session");
}

CarParts::State CarParts::state(vise::Host host) noexcept
{
    if (current == State::unchecked)
        find_functions(host);
    return current;
}

bool CarParts::slots(vise::Host host, NativeHandle car, HashList& found) noexcept
{
    return choices(host, car, 0, found);
}

bool CarParts::choices(vise::Host host, NativeHandle car, std::uint32_t slot, HashList& found) noexcept
{
    found.count = 0;
    if (state(host) != State::ready)
        return false;
    const auto access = guarded_list(functions, car, slot, found);
    if (access == Access::fault)
        give_up(host);
    return access == Access::done;
}

std::optional<std::uint32_t> CarParts::fitted(vise::Host host, NativeHandle car, std::uint32_t slot) noexcept
{
    if (state(host) != State::ready)
        return std::nullopt;
    std::uint32_t part = 0;
    const auto access = guarded_fitted(functions, car, slot, part);
    if (access == Access::fault)
        give_up(host);
    return access == Access::done ? std::optional(part) : std::nullopt;
}

bool CarParts::find_paints(vise::Host host, PaintScan& scan, HashList& found) noexcept
{
    found.count = 0;
    if (state(host) != State::ready)
        return false;
    const auto access = guarded_scan(functions, scan, found);
    if (access == Access::fault)
        give_up(host);
    return access == Access::done;
}

}
