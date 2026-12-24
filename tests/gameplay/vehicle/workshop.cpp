#include "gameplay/vehicle/garage/saved/valet.hpp"
#include "../world.hpp"

#include <windows.h>

#include <cstring>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static constexpr std::uint32_t engine_slot = 0x1324C9DA, spoiler_slot = 0x8CB81681, trunk_slot = 0xB55E9119;
static constexpr std::uint32_t stage_one = 0x0E6D1C70, factory_spoiler = 0x51, race_wing = 0x53E6424C, last_spoiler = 0x53;
static constexpr std::uint32_t red_paint = 0xA1, blue_paint = 0xA2, black_paint = 0xA3, black_trim = 0xB1;

static test::World world;
static std::uint64_t now = 0;
static bool broken = false;
static int open_lists = 0;
static std::array<std::uint8_t, 0x100> vehicle_memory{};
static std::map<std::uint32_t, std::vector<std::uint32_t>> choices;

static void fill(GameList* list, const std::vector<std::uint32_t>& items)
{
    list->capacity = list->count = static_cast<std::uint32_t>(items.size());
    list->items = items.empty() ? nullptr : new std::uint32_t[items.size()];
    std::copy(items.begin(), items.end(), list->items);
    open_lists += !items.empty();
}

static std::vector<std::uint8_t> database(0x1000);
static std::vector<std::uint32_t> offsets;
static std::array<std::uint8_t, 0x20> paint_catalog{};
static std::uintptr_t catalog_at = 0, items_at = 0;

static void add_item(std::uint32_t hash, std::uint32_t slot)
{
    const auto offset = static_cast<std::uint32_t>(0x100 + offsets.size() * 0x100);
    auto* item = database.data() + offset;
    auto* meta = item + 0x80;
    const auto meta_at = reinterpret_cast<std::uintptr_t>(meta);
    item[0x19] = 1;
    std::memcpy(item + 0x20, &hash, sizeof(hash));
    std::memcpy(item + 0x10, &meta_at, sizeof(meta_at));
    std::memcpy(meta + 0x0C, &slot, sizeof(slot));
    offsets.push_back(offset);
}

static const PartFunctions functions{
    [](const vise::NativeHandle* handle) -> std::uintptr_t {
        CHECK(reinterpret_cast<std::uintptr_t>(handle) % 16 == 0);
        if (broken)
            RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        return *handle == world.vehicle ? reinterpret_cast<std::uintptr_t>(vehicle_memory.data()) : 0;
    },
    [](std::uint32_t id) -> std::uintptr_t { return id == 7; },
    [](std::uint32_t* part, std::uint32_t, std::uint32_t slot) {
        *part = world.on_car.contains(slot) ? world.on_car[slot] : 0;
    },
    [](std::uint32_t, GameList* list) {
        std::vector<std::uint32_t> slots;
        for (const auto& [slot, parts] : choices)
            slots.push_back(slot);
        fill(list, slots);
    },
    [](std::uint32_t, std::uint32_t slot, GameList* list) { fill(list, choices[slot]); },
    [](void* items) {
        delete[] static_cast<std::uint32_t*>(items);
        --open_lists;
    },
    &catalog_at, &items_at
};

static void reset()
{
    world = {};
    world.in_vehicle = true;
    broken = false;
    const std::uint32_t id = 7;
    std::memcpy(vehicle_memory.data() + 0x9C, &id, sizeof(id));
    choices = {{engine_slot, {stage_one, 0x12}}, {spoiler_slot, {factory_spoiler, race_wing, last_spoiler}},
               {trunk_slot, {}}, {primary_slot, {}}, {secondary_slot, {}}};
    world.part_slots = {{stage_one, engine_slot}, {0x12, engine_slot}, {factory_spoiler, spoiler_slot},
                        {race_wing, spoiler_slot}, {last_spoiler, spoiler_slot}, {red_paint, primary_slot},
                        {blue_paint, primary_slot}, {black_paint, primary_slot}, {black_trim, secondary_slot}};
    world.paints = {{red_paint, {210, 10, 10}}, {blue_paint, {10, 70, 220}}, {black_paint, {5, 5, 5}},
                    {black_trim, {0, 0, 0}}};
    world.on_car = {{spoiler_slot, factory_spoiler}, {primary_slot, blue_paint}, {secondary_slot, black_trim}};

    std::fill(database.begin(), database.end(), std::uint8_t{});
    offsets.clear();
    add_item(race_wing, spoiler_slot);
    for (const auto paint : {red_paint, blue_paint, black_paint})
        add_item(paint, primary_slot);
    offsets.push_back(0);
    add_item(black_trim, secondary_slot);
    const auto count = static_cast<std::uint32_t>(offsets.size());
    const auto offsets_at = reinterpret_cast<std::uintptr_t>(offsets.data());
    std::memcpy(paint_catalog.data() + 0x14, &count, sizeof(count));
    std::memcpy(paint_catalog.data() + 0x18, &offsets_at, sizeof(offsets_at));
    catalog_at = reinterpret_cast<std::uintptr_t>(paint_catalog.data());
    items_at = reinterpret_cast<std::uintptr_t>(database.data());
}

static ToolResult run(vise::Host host, Workshop& workshop, std::uint64_t duration = 3000)
{
    for (const auto end = now + duration; now < end; now += 16) {
        if (const auto result = workshop.update(host, now); result != ToolResult::none)
            return result;
    }
    return ToolResult::none;
}

static std::uint8_t slot_index(std::uint32_t hash)
{
    const auto known = parts::slots();
    const auto slot = std::find_if(known.begin(), known.end(), [hash](const auto& entry) { return entry.hash == hash; });
    CHECK(slot != known.end());
    return static_cast<std::uint8_t>(slot - known.begin());
}

static void test_parts(vise::Host host)
{
    reset();
    Workshop workshop{CarParts(functions)};
    auto shelf = workshop.shelf(host, world.vehicle);
    CHECK(shelf.in_car && shelf.count == 2 && shelf.in_group(parts::Group::body) == 1);
    CHECK(shelf.at(parts::Group::body, 0)->choices == 3 && !shelf.at(parts::Group::body, 1));
    workshop.open_slot(host, world.vehicle, slot_index(spoiler_slot), shelf);
    CHECK(shelf.choices.count == 3 && shelf.fitted == factory_spoiler && !workshop.shelf(host, {}).in_car);

    CHECK(workshop.back_to_stock(host) == ToolResult::nothing_changed);
    CHECK(workshop.fit(host, slot_index(spoiler_slot), race_wing) == ToolResult::fitting);
    CHECK(workshop.fit(host, slot_index(spoiler_slot), last_spoiler) == ToolResult::still_fitting);
    CHECK(run(host, workshop) == ToolResult::part_fitted && world.on_car[spoiler_slot] == race_wing);

    world.refused_parts.insert(last_spoiler);
    world.part_calls = 0;
    CHECK(workshop.fit(host, slot_index(spoiler_slot), last_spoiler) == ToolResult::fitting);
    CHECK(run(host, workshop) == ToolResult::part_refused && world.on_car[spoiler_slot] == race_wing);
    const int calls = world.part_calls;
    CHECK(calls <= 5 && run(host, workshop) == ToolResult::none && world.part_calls == calls);

    CHECK(workshop.full_upgrade(host) == ToolResult::fitting && run(host, workshop) == ToolResult::fully_upgraded);
    CHECK(world.on_car.contains(engine_slot) && workshop.full_upgrade(host) == ToolResult::fully_upgraded);
    CHECK(workshop.back_to_stock(host) == ToolResult::fitting && run(host, workshop) == ToolResult::stock_again);
    CHECK(world.on_car[spoiler_slot] == factory_spoiler && !world.on_car.contains(engine_slot));
    CHECK(workshop.fit(host, slot_index(trunk_slot), factory_part) == ToolResult::nothing_changed);

    world.in_vehicle = false;
    CHECK(workshop.full_upgrade(host) == ToolResult::no_vehicle);
    CHECK(!open_lists);
}

static void test_paint(vise::Host host)
{
    reset();
    Workshop workshop{CarParts(functions)};
    const auto colors = workshop.colors(host, world.vehicle);
    CHECK(colors.known[0] && colors.colors[0] == (PaintColor{10, 70, 220}) && !colors.has_third && !colors.known[2]);

    CHECK(workshop.paint(host, PaintLayer::primary, {200, 20, 20}) == ToolResult::reading_paints);
    CHECK(run(host, workshop) == ToolResult::none && world.on_car[primary_slot] == red_paint);
    CHECK(!workshop.reading_paints());
    for (const auto color : {PaintColor{0, 0, 255}, PaintColor{0, 0, 0}, PaintColor{255, 0, 0}, PaintColor{12, 12, 14}}) {
        CHECK(workshop.paint(host, PaintLayer::primary, color) == ToolResult::none);
        workshop.update(host, now += 16);
    }
    CHECK(run(host, workshop) == ToolResult::none && world.on_car[primary_slot] == black_paint);

    CHECK(workshop.paint(host, PaintLayer::third, {1, 1, 1}) == ToolResult::none);
    CHECK(run(host, workshop) == ToolResult::no_third_color);
    world.refused_parts.insert(red_paint);
    workshop.paint(host, PaintLayer::primary, {200, 20, 20});
    CHECK(run(host, workshop) == ToolResult::paint_refused && world.on_car[primary_slot] == black_paint);
    CHECK(workshop.back_to_stock(host) == ToolResult::nothing_changed);
    CHECK(workshop.original_paint(host) == ToolResult::fitting && run(host, workshop) == ToolResult::paint_restored);
    CHECK(world.on_car[primary_slot] == blue_paint);

    items_at = 0;
    Workshop unread{CarParts(functions)};
    CHECK(unread.paint(host, PaintLayer::primary, {}) == ToolResult::reading_paints);
    CHECK(run(host, unread) == ToolResult::paints_unreadable && run(host, unread) == ToolResult::none);
}

static void test_saved_car(vise::Host host)
{
    reset();
    CarTools tools{Workshop{CarParts(functions)}};
    Valet valet;
    SavedCar saved;
    world.on_car[engine_slot] = stage_one;
    world.on_car[spoiler_slot] = race_wing;
    world.dirt = 0.3f;
    CHECK(look_over(host, tools, false, saved) == ToolResult::none);
    CHECK(saved.vehicle == catalog::find_hash(world.model) && saved.dirt == 3 && saved.parts.count == 5);
    CHECK(saved.parts.in(engine_slot) == stage_one && saved.parts.in(trunk_slot) == 0u);

    world.on_car = {{spoiler_slot, factory_spoiler}, {primary_slot, red_paint}, {secondary_slot, black_trim}};
    world.dirt = 0;
    world.refused_parts.insert(race_wing);
    world.part_calls = 0;
    CHECK(valet.put_on(host, tools, saved) == ToolResult::fitting);
    CHECK(run(host, tools.workshop) == ToolResult::car_ready);
    CHECK(tools.workshop.taken() == 3 && tools.workshop.wanted() == 4 && world.part_calls <= 8);
    CHECK(world.on_car[engine_slot] == stage_one && world.on_car[primary_slot] == blue_paint);
    CHECK(world.on_car[spoiler_slot] == factory_spoiler);
    valet.finish(host, tools, now);
    CHECK(world.dirt > 0.29f && world.dirt < 0.31f);
    CHECK(tools.workshop.back_to_stock(host) == ToolResult::fitting);
    CHECK(run(host, tools.workshop) == ToolResult::stock_again && !world.on_car.contains(engine_slot));

    auto other = saved;
    other.vehicle = catalog::find_model("banshee") == saved.vehicle ? 0 : catalog::find_model("banshee");
    CHECK(valet.put_on(host, tools, other) == ToolResult::wrong_model);
    world.model = 0x1234;
    CHECK(look_over(host, tools, false, saved) == ToolResult::cant_save);

    reset();
    tools.workshop.fit(host, slot_index(spoiler_slot), race_wing);
    world.exists = false;
    CHECK(run(host, tools.workshop) == ToolResult::part_refused && !tools.workshop.busy());
}

static void test_fault(vise::Host host)
{
    reset();
    Workshop workshop{CarParts(functions)};
    CHECK(workshop.problem(host) == ToolResult::none);
    broken = true;
    CHECK(!workshop.shelf(host, world.vehicle).in_car && workshop.problem(host) == ToolResult::parts_off);
    CHECK(workshop.full_upgrade(host) == ToolResult::parts_off);
}

int main()
{
    vise_host_api_v1 api{};
    api.size = sizeof(api);
    api.abi_major = VISE_ABI_MAJOR;
    api.abi_minor = VISE_ABI_MINOR;
    api.query_capability = [](void*, vise_str_view_t name, int32_t* present) {
        *present = vise::view(name) == "natives";
        return VISE_OK;
    };
    api.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    const vise::Host host(&api);
    test_parts(host);
    test_paint(host);
    test_saved_car(host);
    test_fault(host);
    std::puts("workshop tests passed");
}
