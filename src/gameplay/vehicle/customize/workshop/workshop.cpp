#include "workshop.hpp"
#include "gameplay/player/player.hpp"
#include "gameplay/vehicle/current.hpp"
#include "gameplay/vehicle/customize/names/parts.hpp"

namespace veyron {

using vise::game::NativeInvoker;
using vise::NativeHandle;

static constexpr std::array<std::uint32_t, 8> upgrade_slots = {
    0x1324C9DA, 0x3A25339A, 0x03BC4FB4, 0xE6DE018F, 0xFB1F80FF, 0xDA2AA669, 0xBA5DEDEE, 0x3850B474
};

static constexpr std::array<std::uint32_t, 3> never_saved = {0x8C570222, 0xA622A940, 0x18824E6B};

static bool is_paint(std::uint32_t slot) noexcept
{
    return slot == primary_slot || slot == secondary_slot || slot == other_secondary_slot || slot == third_slot;
}

static std::uint32_t best_of(std::span<const std::uint32_t> choices) noexcept
{
    std::uint32_t best = choices.back();
    int highest = -1;
    for (const auto part : choices) {
        const auto name = parts::name_of(part);
        const bool ranked = name.label.find("Stage") != std::string_view::npos ||
                            name.label.find("Level") != std::string_view::npos;
        if (ranked && name.number > highest) {
            highest = name.number;
            best = part;
        }
    }
    return best;
}

ToolResult Workshop::problem(vise::Host host) noexcept
{
    switch (parts.state(host)) {
    case CarParts::State::ready: return ToolResult::none;
    case CarParts::State::faulted: return ToolResult::parts_off;
    default: return ToolResult::needs_known_build;
    }
}

PartShelf Workshop::shelf(vise::Host host, NativeHandle car) noexcept
{
    PartShelf shelf;
    HashList found;
    if (!car.valid() || !parts.slots(host, car, found))
        return shelf;
    shelf.in_car = true;
    const auto known = parts::slots();
    const auto held = found.view();
    HashList choices;
    for (std::size_t i = 0; i < known.size() && shelf.count < shelf.slots.size(); ++i) {
        if (std::find(held.begin(), held.end(), known[i].hash) != held.end() &&
            parts.choices(host, car, known[i].hash, choices) && choices.count)
            shelf.slots[shelf.count++] = {static_cast<std::uint8_t>(i), choices.count};
    }
    return shelf;
}

void Workshop::open_slot(vise::Host host, NativeHandle car, std::uint8_t slot, PartShelf& shelf) noexcept
{
    const auto known = parts::slots();
    if (slot >= known.size())
        return;
    if (shelf.open != slot) {
        parts.choices(host, car, known[slot].hash, shelf.choices);
        shelf.open = slot;
    }
    shelf.fitted = parts.fitted(host, car, known[slot].hash).value_or(0);
}

PartSet Workshop::everything_on(vise::Host host, NativeHandle car) noexcept
{
    PartSet set;
    HashList slots;
    if (!parts.slots(host, car, slots))
        return set;
    for (const auto slot : slots.view()) {
        if (std::find(never_saved.begin(), never_saved.end(), slot) != never_saved.end())
            continue;
        if (const auto part = parts.fitted(host, car, slot))
            set.add({slot, *part});
    }
    return set;
}

ToolResult Workshop::find_car(vise::Host host, NativeHandle& car) noexcept
{
    if (const auto result = problem(host); result != ToolResult::none)
        return result;
    NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    if (const auto result = current_vehicle(NativeInvoker(host), ped, car); result != ToolResult::none)
        return result;
    return fitter.busy() ? ToolResult::still_fitting : ToolResult::none;
}

ToolResult Workshop::begin(Work kind, NativeHandle car, const PartSet& wanted, bool remember) noexcept
{
    work = kind;
    remembering = remember;
    fitter.begin(car, wanted);
    return ToolResult::fitting;
}

ToolResult Workshop::fit(vise::Host host, std::uint8_t slot, std::uint32_t part) noexcept
{
    NativeHandle car;
    if (const auto result = find_car(host, car); result != ToolResult::none)
        return result;
    if (slot >= parts::slots().size())
        return ToolResult::unavailable;
    const auto hash = parts::slots()[slot].hash;
    if (part == factory_part) {
        const auto* before = originals.of(car);
        const auto original = before ? before->in(hash) : std::nullopt;
        if (!original)
            return ToolResult::nothing_changed;
        part = *original;
    }
    PartSet wanted;
    wanted.add({hash, part});
    return begin(Work::part, car, wanted);
}

ToolResult Workshop::full_upgrade(vise::Host host) noexcept
{
    NativeHandle car;
    if (const auto result = find_car(host, car); result != ToolResult::none)
        return result;
    PartSet wanted;
    HashList choices;
    bool upgradable = false;
    for (const auto slot : upgrade_slots) {
        if (!parts.choices(host, car, slot, choices) || !choices.count)
            continue;
        upgradable = true;
        const auto best = best_of(choices.view());
        if (parts.fitted(host, car, slot) != best)
            wanted.add({slot, best});
    }
    if (!wanted.count)
        return upgradable ? ToolResult::fully_upgraded : ToolResult::no_upgrades;
    return begin(Work::upgrade, car, wanted);
}

ToolResult Workshop::put_back(vise::Host host, Work kind) noexcept
{
    NativeHandle car;
    if (const auto result = find_car(host, car); result != ToolResult::none)
        return result;
    PartSet wanted;
    if (const auto* before = originals.of(car)) {
        for (const auto item : before->view()) {
            if (is_paint(item.slot) == (kind == Work::paint) && parts.fitted(host, car, item.slot) != item.part)
                wanted.add(item);
        }
    }
    if (kind == Work::paint)
        painter.stop();
    return wanted.count ? begin(kind, car, wanted) : ToolResult::nothing_changed;
}

ToolResult Workshop::back_to_stock(vise::Host host) noexcept
{
    return put_back(host, Work::stock);
}

ToolResult Workshop::original_paint(vise::Host host) noexcept
{
    return put_back(host, Work::paint);
}

ToolResult Workshop::paint(vise::Host host, PaintLayer layer, PaintColor color) noexcept
{
    NativeHandle car;
    if (const auto result = find_car(host, car); result != ToolResult::none)
        return result;
    painter.paint(car, layer, color);
    return painter.reading() ? ToolResult::reading_paints : ToolResult::none;
}

ToolResult Workshop::put_on(vise::Host host, NativeHandle car, const PartSet& saved, bool remember) noexcept
{
    if (const auto result = problem(host); result != ToolResult::none)
        return result;
    if (fitter.busy())
        return ToolResult::still_fitting;
    painter.stop();
    return begin(Work::saved, car, saved, remember);
}

ToolResult Workshop::finished() const noexcept
{
    switch (work) {
    case Work::part: return fitter.all_taken() ? ToolResult::part_fitted : ToolResult::part_refused;
    case Work::stock: return fitter.all_taken() ? ToolResult::stock_again : ToolResult::some_parts;
    case Work::paint: return fitter.all_taken() ? ToolResult::paint_restored : ToolResult::paint_refused;
    case Work::upgrade: return fitter.all_taken() ? ToolResult::fully_upgraded : ToolResult::some_parts;
    case Work::saved: return ToolResult::car_ready;
    default: return ToolResult::none;
    }
}

ToolResult Workshop::update(vise::Host host, std::uint64_t now) noexcept
{
    if (fitter.busy())
        return fitter.update(host, parts, remembering ? &originals : nullptr, now) ? finished() : ToolResult::none;
    return painter.update(host, parts, originals, now);
}

}
