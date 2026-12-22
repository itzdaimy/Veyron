#include "gameplay/player/movement/movement.hpp"
#include "gameplay/toggles.hpp"
#include "gameplay/tools.hpp"
#include "gameplay/weapons/weapons.hpp"
#include "gameplay/world/effects.hpp"
#include "world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;

static void test_ammo_toggles(vise::Host host)
{
    world = {};
    Toggles toggles;
    const auto both = bit(Toggle::infinite_ammo) | bit(Toggle::no_reload);
    toggles.update(host, both, 1000);
    CHECK(toggles.applied() == both && world.endless.contains(42) && world.full_clips.contains(42));
    world.former = world.player;
    world.player = {43, 0x4321};
    toggles.update(host, both, 1300);
    CHECK(!world.endless.contains(42) && world.endless.contains(43) && world.full_clips.contains(43));
    toggles.update(host, 0, 1310);
    CHECK(!toggles.applied() && world.endless.empty() && world.full_clips.empty());
}

static void test_weapon_effects(vise::Host host)
{
    world = {};
    WeaponEffects weapons;
    weapons.update(host, {}, 1000);
    CHECK(!world.calls);
    world.mission = true;
    weapons.update(host, {10, SpecialAmmo::explosive}, 1010);
    CHECK(world.damage[42] == 10 && world.damage_types == 19 && world.explosive_ammo && !world.fire_ammo);
    weapons.update(host, {10, SpecialAmmo::fire}, 1020);
    CHECK(!world.explosive_ammo && world.fire_ammo);
    world.former = world.player;
    world.player = {43, 0x4321};
    weapons.update(host, {10, SpecialAmmo::fire}, 1300);
    CHECK(world.damage[42] == 1 && world.damage[43] == 10);
    weapons.update(host, {}, 1310);
    CHECK(world.damage[43] == 1 && !world.fire_ammo && !world.explosive_ammo);
    const int calls = world.calls;
    weapons.update(host, {}, 2000);
    CHECK(world.calls == calls);
}

static void test_refill(vise::Host host)
{
    world = {};
    world.mission = true;
    Gameplay gameplay;
    CHECK(gameplay.run(host, Tool::refill_ammo, 0, 0) == ToolResult::ammo_refilled);
    world.refillable = false;
    CHECK(gameplay.run(host, Tool::refill_ammo, 0, 0) == ToolResult::no_ammo);
}

static void test_weather(vise::Host host)
{
    world = {};
    Gameplay gameplay;
    CHECK(gameplay.run(host, Tool::set_weather, 5, 0) == ToolResult::checking && gameplay.pending());
    CHECK(gameplay.update(host, 20) == ToolResult::weather_set && !gameplay.pending());
    CHECK(world.weather == vise::game::World::kWeatherRain && world.fades == 1);
    world.weather_frozen = true;
    CHECK(gameplay.run(host, Tool::set_weather, 11, 100) == ToolResult::checking);
    CHECK(gameplay.update(host, 120) == ToolResult::weather_set && world.fades == 1 && world.weather_frozen);
    CHECK(world.weather == vise::game::World::kWeatherSnow);
    world.apply = false;
    CHECK(gameplay.run(host, Tool::set_weather, 0, 200) == ToolResult::checking);
    CHECK(gameplay.update(host, 900) == ToolResult::checking);
    CHECK(gameplay.update(host, 1200) == ToolResult::weather_refused && !gameplay.pending());
    CHECK(gameplay.run(host, Tool::set_weather, 12, 1300) == ToolResult::unavailable);
    world.mission = true;
    CHECK(gameplay.run(host, Tool::set_weather, 0, 1400) == ToolResult::in_mission);
}

static void test_world_effects(vise::Host host)
{
    world = {};
    WorldEffects effects;
    effects.update(host, {}, bit(Toggle::god_mode), 1000);
    CHECK(!world.calls);

    const WorldOptions chaos{8, 25, 300, 200};
    const auto freezes = bit(Toggle::freeze_time) | bit(Toggle::freeze_weather);
    effects.update(host, chaos, freezes, 1010);
    CHECK(world.clock_paused && world.weather_frozen && world.wind == 8 && world.game_speed == 0.25f);
    CHECK(world.traffic_cap == 3 && world.traffic == 3 && world.road_traffic == 3 && world.people == 2);
    CHECK(effects.time_scale() == 0.25f && world.standing_people == 1);
    const int densities = world.densities;
    effects.update(host, chaos, freezes, 1020);
    CHECK(world.densities > densities);

    world.mission = true;
    effects.update(host, chaos, freezes, 1300);
    CHECK(!world.clock_paused && !world.weather_frozen && world.wind < 0 && world.game_speed == 1);
    CHECK(world.traffic_cap == 1 && effects.time_scale() == 1);
    const int paused = world.densities;
    effects.update(host, chaos, freezes, 1310);
    CHECK(world.densities == paused);
    world.mission = false;
    effects.update(host, chaos, freezes, 1600);
    CHECK(world.clock_paused && world.game_speed == 0.25f && world.traffic_cap == 3);

    effects.update(host, {0, 100, 0, 0}, 0, 1610);
    CHECK(!world.clock_paused && !world.weather_frozen && world.game_speed == 1 && world.traffic_cap == 1);
    CHECK(world.traffic == 0 && world.people == 0 && world.standing_people == 0 && world.walking_people == 0);
    effects.update(host, {}, 0, 1620);
    const int calls = world.calls;
    effects.update(host, {}, 0, 3000);
    CHECK(world.calls == calls);
}

static void test_slow_running(vise::Host host)
{
    const auto push_at = [&](float time_scale) {
        world = {};
        world.sprinting = true;
        world.velocity = {0, 7, 0};
        Movement movement;
        movement.update(host, 200, 0, 1000, time_scale);
        movement.update(host, 200, 0, 1020, time_scale);
        return world.push.y;
    };
    CHECK(push_at(0.25f) > 0 && push_at(0.25f) < push_at(1));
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
    test_ammo_toggles(host);
    test_weapon_effects(host);
    test_refill(host);
    test_weather(host);
    test_world_effects(host);
    test_slow_running(host);
    std::puts("effects tests passed");
}
