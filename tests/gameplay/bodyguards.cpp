#include "gameplay/player/bodyguards/squad.hpp"
#include "crowd.hpp"

#include <algorithm>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;
static test::Crowd crowd;
static std::uint64_t clock_ms;

static void reset()
{
    world = {};
    world.ground = 29.f;
    crowd = {};
    clock_ms = 1000;
}

static ToolResult step(vise::Host host, Squad& squad, const GuardOptions& options = {}, std::uint64_t passed = 500,
                       bool settled = true)
{
    clock_ms += passed;
    return squad.update(host, options, settled, clock_ms);
}

static ToolResult hire(vise::Host host, Squad& squad, const GuardOptions& options = {})
{
    if (const auto result = squad.hire(host, options, clock_ms); result != ToolResult::hiring)
        return result;
    for (int i = 0; i < 100; ++i) {
        if (const auto result = step(host, squad, options, 100); result != ToolResult::none)
            return result;
    }
    return ToolResult::none;
}

static test::Person& newest()
{
    return crowd.people.rbegin()->second;
}

static void test_hiring(vise::Host host)
{
    reset();
    Squad squad;
    CHECK(squad.bring(host) == ToolResult::no_guards && squad.heal(host) == ToolResult::no_guards);
    CHECK(squad.dismiss(host) == ToolResult::no_guards);
    for (int i = 0; i < most_guards; ++i) {
        CHECK(hire(host, squad) == ToolResult::guard_hired && squad.size() == i + 1);
        const auto& guard = newest();
        CHECK(guard.grouped && guard.mission && guard.buddy && guard.side == test::Crowd::players_side);
        CHECK(guard.position.z > 30 && !guard.invincible && crowd.freed == guard.model);
        for (const auto& [id, other] : crowd.people)
            CHECK(&other == &guard || std::hypot(other.position.x - guard.position.x, other.position.y - guard.position.y) > 1);
    }
    CHECK(hire(host, squad) == ToolResult::guards_full && crowd.created == most_guards);
    CHECK(squad.heal(host) == ToolResult::guards_healed);
    CHECK(std::all_of(crowd.people.begin(), crowd.people.end(), [](const auto& entry) { return entry.second.health == 200; }));
    CHECK(squad.dismiss(host) == ToolResult::guards_gone && !squad.size() && crowd.deleted == most_guards);
}

static void test_refusals(vise::Host host)
{
    reset();
    Squad squad;
    crowd.shows_up = false;
    CHECK(hire(host, squad) == ToolResult::guard_missing && !squad.size() && !squad.hiring());
    crowd.loads = false;
    CHECK(hire(host, squad) == ToolResult::model_timeout && crowd.freed);
    crowd.loads = true;
    crowd.shows_up = true;
    crowd.arriving_side = vise::game::Ped::kRelCop;
    CHECK(hire(host, squad) == ToolResult::guard_is_police && crowd.people.empty() && !squad.size());
    crowd.arriving_side = 1;

    CHECK(squad.hire(host, {}, clock_ms) == ToolResult::hiring && squad.hire(host, {}, clock_ms) == ToolResult::hiring);
    CHECK(squad.dismiss(host) == ToolResult::guards_gone && !squad.hiring());
    world.ground = 5.f;
    CHECK(hire(host, squad) == ToolResult::no_ground);
    world.ground = 29.f;
    world.mission = true;
    CHECK(hire(host, squad) == ToolResult::in_mission);
    world.mission = false;
    crowd.create = 0;
    Squad older;
    CHECK(hire(host, older) == ToolResult::needs_newer_vise);
}

static void test_strangers(vise::Host host)
{
    reset();
    Squad squad;
    CHECK(hire(host, squad) == ToolResult::guard_hired);
    const auto model = newest().model;
    const auto spot = newest().position;
    CHECK(squad.dismiss(host) == ToolResult::guards_gone);

    const auto lookalike = crowd.add(model, spot);
    const auto other = crowd.add(model + 1, spot);
    crowd.shows_up = false;
    CHECK(hire(host, squad) == ToolResult::guard_missing);
    CHECK(!crowd.people[lookalike].mission && !crowd.people[other].mission);
}

static void test_weapons(vise::Host host)
{
    reset();
    Squad squad;
    CHECK(hire(host, squad) == ToolResult::guard_hired);
    for (int i = 0; i < 6; ++i)
        CHECK(step(host, squad) == ToolResult::none);
    CHECK(!newest().gives);
    const GuardOptions rifle{.weapon = GuardWeapon::rifle};
    for (int i = 0; i < 6; ++i)
        CHECK(step(host, squad, rifle) == ToolResult::none);
    CHECK(newest().gives == 1 && newest().in_hand == 0x298D4E30);

    crowd.weapons_arrive = false;
    int complaints = 0;
    for (int i = 0; i < 60; ++i)
        complaints += step(host, squad, {.weapon = GuardWeapon::smg}) == ToolResult::guard_unarmed;
    CHECK(complaints == 1 && newest().gives == 7 && newest().in_hand == 0x298D4E30);
}

static void test_care(vise::Host host)
{
    reset();
    Squad squad;
    hire(host, squad);
    hire(host, squad);
    auto& first = crowd.people.begin()->second;
    step(host, squad, {.god_mode = true});
    CHECK(first.invincible && newest().invincible);
    step(host, squad);
    CHECK(!first.invincible);
    first.fleeing = true;
    first.side = 5;
    step(host, squad);
    CHECK(first.clears == 1 && first.side == test::Crowd::players_side);

    world.position = {500, 500, 30};
    step(host, squad, {}, 500, false);
    CHECK(first.position.x < 100);
    first.shooting = true;
    step(host, squad);
    CHECK(first.position.x < 100 && newest().position.x > 400);
    first.shooting = false;
    step(host, squad, {}, 11'000);
    CHECK(first.position.x > 400);

    first.dead = true;
    step(host, squad);
    CHECK(squad.size() == 1 && first.let_go && !newest().let_go);
}

static void test_riding(vise::Host host)
{
    reset();
    Squad squad;
    crowd.seats = 1;
    hire(host, squad);
    hire(host, squad);
    world.in_vehicle = true;
    const auto riding = [] {
        return std::count_if(crowd.people.begin(), crowd.people.end(), [](const auto& entry) { return entry.second.ride.valid(); });
    };
    step(host, squad);
    step(host, squad, {}, 5000);
    CHECK(riding() == 0);
    step(host, squad, {}, 1500);
    CHECK(riding() == 1);
    for (int i = 0; i < 20; ++i)
        step(host, squad);
    CHECK(riding() == 1);
    world.in_vehicle = false;
    step(host, squad);
    step(host, squad, {}, 6000);
    CHECK(riding() == 0);
    world.in_vehicle = true;
    crowd.seats = 3;
    CHECK(squad.bring(host) == ToolResult::guards_brought && riding() == 2);
}

static void test_endings(vise::Host host)
{
    const auto together = [&](Squad& squad) {
        reset();
        hire(host, squad);
        hire(host, squad);
        CHECK(squad.size() == 2);
    };
    const auto everyone_free = [] {
        return std::all_of(crowd.people.begin(), crowd.people.end(), [](const auto& entry) {
            return entry.second.let_go && !entry.second.grouped && !entry.second.buddy && !entry.second.invincible;
        });
    };
    Squad squad;
    together(squad);
    world.alive = false;
    CHECK(step(host, squad) == ToolResult::none && squad.size() == 2);
    world.alive = true;
    world.mission = true;
    CHECK(step(host, squad) == ToolResult::none && !squad.size() && everyone_free());
    together(squad);
    world.switching = true;
    step(host, squad, {.god_mode = true});
    CHECK(!squad.size() && everyone_free());
    together(squad);
    world.former = world.player;
    world.player = {43, 0x4321};
    step(host, squad);
    CHECK(!squad.size() && everyone_free());
    together(squad);
    CHECK(squad.hire(host, {}, clock_ms) == ToolResult::hiring);
    world.mission = true;
    CHECK(step(host, squad) == ToolResult::in_mission && !squad.hiring() && !squad.size() && everyone_free());
}

int main()
{
    vise_host_api_v1 api{};
    api.size = sizeof(api);
    api.abi_major = VISE_ABI_MAJOR;
    api.abi_minor = VISE_ABI_MINOR;
    api.query_capability = [](void*, vise_str_view_t, int32_t* present) {
        *present = 1;
        return VISE_OK;
    };
    api.resolve_native_name = [](void*, vise_str_view_t name, std::uint64_t* hash) {
        return crowd.resolve(vise::view(name), *hash) ? VISE_OK : world.resolve(vise::view(name), *hash);
    };
    api.invoke_native = [](void*, std::uint64_t hash, vise_native_ctx_v1* call) {
        const auto handled = crowd.invoke(world, hash, *call);
        return handled ? *handled : world.invoke(hash, *call);
    };
    const vise::Host host(&api);
    test_hiring(host);
    test_refusals(host);
    test_strangers(host);
    test_weapons(host);
    test_care(host);
    test_riding(host);
    test_endings(host);
    std::puts("bodyguard tests passed");
}
