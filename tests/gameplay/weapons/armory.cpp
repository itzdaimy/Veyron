#include "gameplay/tools.hpp"
#include "gameplay/weapons/ammo.hpp"
#include "gameplay/weapons/armory.hpp"
#include "../world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;
static std::uint64_t now = 1000;

static constexpr std::uint32_t pistol = 0x5875B5DC;
static constexpr std::uint32_t rifle = 0x5DD5E66D;
static constexpr std::uint32_t shotgun = 0x2E40179C;
static constexpr std::uint32_t minigun = 0xD1882243;
static constexpr std::uint32_t hammer = 0x027DF103;
static constexpr std::uint32_t molotov = 0x517AB3F0;

static ToolResult wait_for(Armory& armory, vise::Host host)
{
    auto result = ToolResult::none;
    for (int i = 0; i < 5000 && result == ToolResult::none; ++i)
        result = armory.update(host, now += 16);
    CHECK(!armory.busy());
    return result;
}

static void test_catalog()
{
    std::set<std::uint32_t> hashes;
    std::size_t shown = 0;
    for (const auto& weapon : arsenal::weapons())
        CHECK(hashes.insert(weapon.hash).second && !weapon.name.empty() && arsenal::find(weapon.hash) == &weapon);
    for (int kind = 0; kind <= static_cast<int>(arsenal::Kind::thrown); ++kind) {
        const auto list = arsenal::weapons(static_cast<arsenal::Kind>(kind));
        CHECK(!list.empty());
        for (const auto& weapon : list)
            CHECK(static_cast<int>(weapon.kind) == kind);
        shown += list.size();
    }
    CHECK(shown == 88 && !arsenal::find(1));
    for (const auto& preset : presets) {
        for (const auto weapon : preset.loadout)
            CHECK(arsenal::find(weapon));
    }
}

static void test_giving(vise::Host host)
{
    world = {};
    Armory armory;
    CHECK(armory.give(host, rifle, now) == ToolResult::fetching && armory.busy());
    CHECK(armory.give(host, pistol, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::weapon_ready && armory.weapon() == rifle);
    CHECK(world.carried == std::vector{rifle} && world.ammo[rifle] == 120 && world.in_hand == rifle && world.gives == 1);
    world.ammo.clear();
    CHECK(armory.give(host, rifle, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::weapon_ready && world.gives == 1 && world.ammo[rifle] == 120);

    world.carried = {rifle, shotgun};
    CHECK(armory.give(host, minigun, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::weapon_ready && world.swaps == 1);
    CHECK((world.carried == std::vector{shotgun, minigun}));
    CHECK(armory.give(host, molotov, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::weapon_ready && world.ammo[molotov] == 120 && world.in_hand == minigun);

    world.refused = {pistol};
    CHECK(armory.give(host, pistol, now) == ToolResult::fetching);
    const int before = world.gives;
    CHECK(wait_for(armory, host) == ToolResult::weapon_refused && world.gives - before <= 20);
    world.mission = true;
    CHECK(armory.give(host, pistol, now) == ToolResult::in_mission && !armory.busy());
    world = {};
    world.give_item = 0;
    Armory old;
    CHECK(old.give(host, pistol, now) == ToolResult::needs_newer_vise);
}

static void test_loadouts(vise::Host host)
{
    world = {};
    Armory armory;
    CHECK(armory.equip(host, {}, now) == ToolResult::loadout_empty);
    world.carried = {shotgun, minigun, 0xA0F6D6A7, hammer};
    CHECK(armory.equip(host, {rifle, shotgun, molotov}, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::loadout_ready && armory.arrived() == 3 && armory.expected() == 3);
    const std::set held(world.carried.begin(), world.carried.end());
    CHECK((held == std::set<std::uint32_t>{rifle, shotgun, molotov, 0xA0F6D6A7, hammer}));
    CHECK(world.in_hand == rifle && world.ammo[shotgun] == 120 && world.armor[5] == 80 && !world.swaps);

    const auto saved = carried_weapons(vise::game::NativeInvoker(host), world.player);
    CHECK(saved.count == 5 && saved.contains(hammer));
    world.carried.clear();
    world.refused = {hammer};
    CHECK(armory.equip(host, saved, now) == ToolResult::fetching);
    CHECK(wait_for(armory, host) == ToolResult::loadout_partial && armory.arrived() == 4 && armory.expected() == 5);

    CHECK(armory.equip(host, saved, now) == ToolResult::fetching);
    world.alive = false;
    CHECK(armory.update(host, now += 16) == ToolResult::no_player && !armory.busy());
}

static void test_gear(vise::Host host)
{
    world = {};
    world.mission = true;
    Gameplay gameplay;
    CHECK(gameplay.run(host, Tool::armor, 0, now) == ToolResult::armor_filled && world.armor[0] == 80);
    CHECK(world.player_health == 60);
    CHECK(gameplay.run(host, Tool::fill_all_ammo, 0, now) == ToolResult::no_ammo);
    world.carried = {pistol, molotov, hammer};
    CHECK(gameplay.run(host, Tool::fill_all_ammo, 0, now) == ToolResult::ammo_refilled);
    CHECK(world.ammo[pistol] == 120 && world.ammo[molotov] == 120 && !world.ammo.contains(hammer));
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
    api.resolve_native_name = [](void*, vise_str_view_t name, uint64_t* out) {
        const auto status = world.resolve(vise::view(name), *out);
        return status == VISE_OK && !*out ? VISE_ERR_NOT_FOUND : status;
    };
    api.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    const vise::Host host(&api);
    test_catalog();
    test_giving(host);
    test_loadouts(host);
    test_gear(host);
    std::puts("armory tests passed");
}
