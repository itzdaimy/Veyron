#include "gameplay/player/outfits/tailor.hpp"
#include "world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;
using vise::game::joaat32;

static constexpr std::uint32_t head = 0x10, old_hair = 0x11, new_hair = 0x12, shirt = 0x20, pants = 0x21, cap = 0x22,
                               hoodie = 0x23, patch = 0x30, base = 0x44E21C90;

static test::World world;
static vise_host_api_v1 api{};
static const vise::Host host(&api);

static void reset()
{
    world = {};
    world.character = joaat32("player_lucia");
    world.tags = {{head, joaat32("heads")}, {old_hair, joaat32("hair")}, {new_hair, joaat32("hair")},
                  {shirt, joaat32("tops")}, {pants, joaat32("pants")}, {cap, joaat32("hats")}, {hoodie, joaat32("tops")}};
    world.worn = {{head, 1}, {old_hair, 2}, {shirt, base}, {pants, base}, {patch, 7}};
}

static Outfit saved()
{
    Tailor tailor;
    Outfit outfit;
    CHECK(tailor.measure(host, outfit) == ToolResult::none && world.collections.empty());
    return outfit;
}

static ToolResult finish(Tailor& tailor, std::uint64_t now)
{
    auto result = ToolResult::none;
    for (const auto end = now + 10'000; result == ToolResult::none && now < end; now += 16)
        result = tailor.update(host, now);
    CHECK(!tailor.busy() && world.collections.empty());
    return result;
}

static void test_measure()
{
    reset();
    const auto outfit = saved();
    CHECK(outfit.character == Character::lucia && outfit.clothes.count == 3);
    CHECK(outfit.clothes.has(shirt) && outfit.clothes.has(pants) && outfit.clothes.has(patch));
    CHECK(outfit.clothes.view()[0].variant == base);

    Tailor tailor;
    Outfit other;
    world.worn = {{head, 1}};
    CHECK(tailor.measure(host, other) == ToolResult::nothing_worn);
    world.worn = {{shirt, base}};
    CHECK(tailor.measure(host, other) == ToolResult::clothes_unreadable);
    world.mission = true;
    CHECK(tailor.measure(host, other) == ToolResult::in_mission);
    world.mission = false;
    world.character = 0;
    CHECK(tailor.measure(host, other) == ToolResult::story_character_only);
    reset();
    world.outfit_item = 0;
    CHECK(Tailor{}.measure(host, other) == ToolResult::needs_newer_vise && world.collections.empty());
}

static void test_wear()
{
    reset();
    const auto outfit = saved();
    const std::map<std::uint32_t, std::uint32_t> later{{head, 1}, {new_hair, 2}, {hoodie, base}, {cap, base}};
    world.worn = later;
    world.outfit_polls = 3;
    Tailor tailor;
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing && world.collections.size() == 1);
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::still_changing);
    CHECK(finish(tailor, 0) == ToolResult::outfit_on && tailor.worn() == 3 && tailor.expected() == 3);
    CHECK((world.worn == std::map<std::uint32_t, std::uint32_t>{
               {head, 1}, {new_hair, 2}, {shirt, base}, {pants, base}, {patch, 7}}));

    CHECK(tailor.undo(host, 0) == ToolResult::changing);
    CHECK(finish(tailor, 0) == ToolResult::clothes_back && world.worn == later);
    CHECK(tailor.undo(host, 0) == ToolResult::no_undo);

    world.character = joaat32("player_jason");
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::saved_for_lucia && world.worn == later);
}

static void test_refusals()
{
    reset();
    auto outfit = saved();
    const auto before = world.worn = {{head, 1}, {new_hair, 2}, {hoodie, base}};
    Tailor tailor;

    world.unknown_clothes = {shirt};
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    CHECK(finish(tailor, 0) == ToolResult::some_clothes && tailor.worn() == 2 && tailor.expected() == 3);

    world.worn = before;
    world.unknown_clothes = {shirt, pants, patch};
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::outfit_refused && world.worn == before);
    world.unknown_clothes = {head};
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::outfit_refused && world.worn == before);
    CHECK(world.collections.empty() && world.dressings == 1);

    world.unknown_clothes = {};
    world.slipping_clothes = {pants};
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    CHECK(finish(tailor, 0) == ToolResult::some_clothes && tailor.worn() == 2);

    reset();
    outfit.clothes.add({old_hair, 9});
    world.worn = before;
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    CHECK(finish(tailor, 0) == ToolResult::some_clothes && !world.worn.contains(old_hair));
}

static void test_interruptions()
{
    reset();
    const auto outfit = saved();
    const auto before = world.worn;
    Tailor tailor;
    world.outfit_polls = 100'000;
    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    CHECK(finish(tailor, 0) == ToolResult::outfit_timed_out && world.worn == before);

    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    world.mission = true;
    CHECK(finish(tailor, 0) == ToolResult::in_mission && world.worn == before);
    world.mission = false;

    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    world.alive = false;
    CHECK(finish(tailor, 0) == ToolResult::no_player);
    world.alive = true;

    CHECK(tailor.wear(host, outfit, 0) == ToolResult::changing);
    world.former = std::exchange(world.player, {43, 0x4321});
    CHECK(finish(tailor, 0) == ToolResult::no_player && !world.dressings);
}

int main()
{
    api.size = sizeof(api);
    api.abi_major = VISE_ABI_MAJOR;
    api.abi_minor = VISE_ABI_MINOR;
    api.query_capability = [](void*, vise_str_view_t, int32_t* present) {
        *present = 1;
        return VISE_OK;
    };
    api.resolve_native_name = [](void*, vise_str_view_t name, std::uint64_t* hash) {
        return world.resolve(vise::view(name), *hash);
    };
    api.invoke_native = [](void*, std::uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    test_measure();
    test_wear();
    test_refusals();
    test_interruptions();
    std::puts("outfit tests passed");
}
