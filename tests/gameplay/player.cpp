#include "gameplay/player/money/money.hpp"
#include "gameplay/player/movement/movement.hpp"
#include "gameplay/tools.hpp"
#include "world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;
using namespace vise::natives;

static test::World world;
static bool outdated = false;

static void test_health(vise::Host host)
{
    world = {};
    Gameplay gameplay;
    world.mission = true;
    CHECK(gameplay.run(host, Tool::heal, 0, 0) == ToolResult::healed);
    CHECK(world.player_health == 200 && world.armor[0] == 80 && world.armor[5] == 80);
    world.armor_limit = 0;
    CHECK(gameplay.run(host, Tool::heal, 0, 0) == ToolResult::healed && world.armor[3] == 100);
}

static void test_wanted(vise::Host host)
{
    world = {};
    world.max_wanted = 6;
    Gameplay gameplay;
    CHECK(gameplay.run(host, Tool::set_wanted, 6, 0) == ToolResult::wanted_set && world.wanted == 6);
    CHECK(gameplay.run(host, Tool::set_wanted, 7, 0) == ToolResult::unavailable);
    world.mission = true;
    CHECK(gameplay.run(host, Tool::set_wanted, 2, 0) == ToolResult::in_mission && world.wanted == 6);
}

static void test_running(vise::Host host)
{
    world = {};
    Movement movement;
    movement.update(host, 100, 0, 1000);
    CHECK(!world.calls);
    world.sprinting = true;
    world.velocity = {0, 7, 0};
    movement.update(host, 200, 0, 1020);
    CHECK(world.pushes == 1 && world.push.y > 0 && world.push.x == 0 && world.fast_legs.contains(world.player.lo));
    const float first = world.push.y;
    for (int tick = 1; tick <= 20; ++tick)
        movement.update(host, 200, 0, 1020 + tick * 20);
    CHECK(world.push.y > first && world.push.y <= 70);
    world.velocity = {0, 1, 0};
    const int pushes = world.pushes;
    movement.update(host, 200, 0, 1440);
    CHECK(world.pushes == pushes);

    world.velocity = {0, 14, 0};
    movement.update(host, 200, 0, 1460);
    world.airborne = true;
    world.velocity = {0, 28, 3};
    movement.update(host, 200, 0, 1480);
    CHECK(world.pushes == pushes + 1 && world.velocity.y == 14 && world.velocity.z == 3);
    world.airborne = false;
    world.in_vehicle = true;
    movement.update(host, 200, 0, 1500);
    CHECK(world.fast_legs.empty());
    const int calls = world.calls;
    movement.update(host, 100, 0, 1520);
    CHECK(world.calls == calls);
}

static void test_jumping(vise::Host host)
{
    world = {};
    Movement movement;
    std::uint64_t now = 1000;
    const auto step = [&](int ticks = 1) {
        for (int i = 0; i < ticks; ++i)
            movement.update(host, 100, bit(Toggle::super_jump), now += 20);
    };
    step();
    CHECK(!movement.safeguards());
    world.jumping = true;
    step();
    CHECK(!world.boosts && movement.safeguards() == (bit(Toggle::god_mode) | bit(Toggle::no_ragdoll)));
    world.airborne = true;
    world.velocity = {0, 5, 2};
    step();
    CHECK(world.boosts == 1 && world.velocity.z > 12 && world.velocity.z < 13);
    step(6);
    world.velocity = {0, 5, 0};
    step(2);
    CHECK(world.pushes > 0 && world.push.z > 0);
    world.position.z += 8;
    step();
    world.position.z -= 8;
    world.airborne = world.jumping = false;
    step();
    CHECK(world.recoveries == 1 && movement.safeguards());
    step(55);
    CHECK(!movement.safeguards());
}

static void test_landing(vise::Host host)
{
    world = {};
    Movement movement;
    std::uint64_t now = 1000;
    const auto step = [&](int ticks = 1) {
        for (int i = 0; i < ticks; ++i)
            movement.update(host, 100, bit(Toggle::no_ragdoll), now += 20);
    };
    world.airborne = true;
    step();
    world.position.z -= 6;
    step();
    world.airborne = false;
    step();
    CHECK(!world.recoveries);
    step(8);
    CHECK(world.recoveries == 1);
    world.position.z += 300;
    world.airborne = true;
    step();
    world.position.z -= 300;
    world.airborne = false;
    step(10);
    CHECK(world.recoveries == 1);
}

static void test_money(vise::Host host)
{
    using money::Account;
    world = {};
    {
        Money old;
        outdated = true;
        CHECK(old.change(host, Account::wallet, 1000) == ToolResult::money_unavailable);
        CHECK(old.balance(host, Account::wallet) == money::unknown);
        outdated = false;
    }
    Money cash;
    CHECK(cash.balance(host, Account::wallet) == 250);
    CHECK(cash.change(host, Account::wallet, 1000) == ToolResult::money_changed && world.wallet == 1250);
    CHECK(cash.change(host, Account::wallet, 1'000'000) == ToolResult::money_changed);
    CHECK(world.wallet == 1'000'000 && cash.total() == 1'000'000);
    CHECK(cash.change(host, Account::wallet, 1000) == ToolResult::money_full);
    CHECK(cash.change(host, Account::stash, -1000) == ToolResult::money_empty);
    CHECK(cash.change(host, Account::bank, -10'000) == ToolResult::money_changed);
    CHECK(world.bank == 0 && cash.total() == 0);
    CHECK(cash.change(host, Account::bank, 50'000) == ToolResult::money_changed && world.bank == 50'000);
    world.bank_busy = true;
    CHECK(cash.change(host, Account::bank, -1000) == ToolResult::money_busy && world.bank == 50'000);
    world.mission = true;
    CHECK(cash.change(host, Account::wallet, -1000) == ToolResult::in_mission && world.wallet == 1'000'000);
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
        return outdated ? VISE_ERR_NOT_FOUND : world.resolve(vise::view(name), *out);
    };
    api.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    const vise::Host host(&api);
    test_health(host);
    test_wanted(host);
    test_running(host);
    test_jumping(host);
    test_landing(host);
    test_money(host);
}
