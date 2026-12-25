#include "gameplay/player/movement/noclip.hpp"
#include "world.hpp"

#include <cmath>
#include <functional>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;
static constexpr float frame = 1.f / 60;

static bool everything_back()
{
    return world.passable.empty() && world.frozen.empty();
}

static void test_flying(vise::Host host)
{
    world = {};
    world.game_view = {0, 0, 0};
    Noclip noclip;
    CHECK(noclip.start(host) == ToolResult::none && noclip.active() && noclip.safe());
    CHECK(world.passable.contains(world.player.lo) && world.frozen.contains(world.player.lo));
    for (int i = 0; i < 60; ++i)
        CHECK(noclip.update(host, CameraSpeed::fast, {.forward = 1}, frame, 0) == ToolResult::none);
    CHECK(world.position.y > 50 && world.position.x == 10 && world.position.z == 30 && world.heading == 0);

    world.game_view = {1.2f, 0, 1.5f};
    world.heading = 0;
    for (int i = 0; i < 60; ++i)
        noclip.update(host, CameraSpeed::fast, {.look_up = 1, .zoom = 1}, frame, 0);
    const auto rest = world.position;
    noclip.update(host, CameraSpeed::fast, {}, frame, 0);
    CHECK(std::fabs(world.position.z - rest.z) < 0.01f && world.heading == 0);
    noclip.update(host, CameraSpeed::fast, {.forward = 1}, frame, 0);
    CHECK(world.heading == 1.5f && world.position.z > rest.z);

    world.position = {500, 600, 70};
    noclip.update(host, CameraSpeed::slow, {}, frame, 0);
    CHECK(std::fabs(world.position.x - 500) < 1 && std::fabs(world.position.z - 70) < 1);
    CHECK(noclip.stop(host, 0) == ToolResult::noclip_stopped && !noclip.active() && everything_back());
    CHECK(noclip.stop(host, 0) == ToolResult::none);
}

static void test_landing(vise::Host host)
{
    world = {};
    world.in_vehicle = true;
    world.ground = 31.f;
    Noclip noclip;
    CHECK(noclip.start(host) == ToolResult::none);
    CHECK(world.passable.contains(world.vehicle.lo) && world.invincible.contains(world.vehicle.lo));
    noclip.stop(host, 1000);
    CHECK(world.position.z == 32.35f && everything_back() && noclip.safe());
    world.airborne = true;
    noclip.land(host, 4000);
    CHECK(noclip.safe() && world.invincible.contains(world.vehicle.lo));
    world.airborne = false;
    noclip.land(host, 4500);
    CHECK(noclip.safe());
    noclip.land(host, 5000);
    CHECK(!noclip.safe() && world.invincible.empty());

    noclip.start(host);
    noclip.stop(host, 0);
    world.airborne = true;
    for (int now = 0; now < 8000; now += 100)
        noclip.land(host, now);
    CHECK(noclip.safe());
    noclip.land(host, 8000);
    CHECK(!noclip.safe() && world.invincible.empty());

    world.ground = 10.f;
    world.position.z = 30;
    noclip.start(host);
    noclip.stop(host, 0);
    CHECK(world.position.z == 30);
    world.in_vehicle = false;
    noclip.start(host);
    CHECK(world.invincible.empty() && world.passable.contains(world.player.lo));
    noclip.stop(host, 0);
}

static void test_endings(vise::Host host)
{
    const std::pair<std::function<void()>, ToolResult> endings[] = {
        {[] { world.mission = true; }, ToolResult::in_mission},
        {[] { world.alive = false; }, ToolResult::no_player},
        {[] { world.switching = true; }, ToolResult::noclip_stopped},
        {[] { world.in_vehicle = false; }, ToolResult::noclip_stopped},
        {[] { world.former = world.player; world.player = {43, 0x4321}; }, ToolResult::noclip_stopped},
    };
    for (const auto& [end, expected] : endings) {
        world = {};
        world.in_vehicle = true;
        Noclip noclip;
        noclip.start(host);
        CHECK(noclip.update(host, CameraSpeed::normal, {}, frame, 0) == ToolResult::none);
        end();
        CHECK(noclip.update(host, CameraSpeed::normal, {}, frame, 0) == expected && !noclip.active() && everything_back());
        noclip.land(host, 9000);
        CHECK(world.invincible.empty() && !noclip.safe());
        CHECK(noclip.update(host, CameraSpeed::normal, {}, frame, 0) == ToolResult::none);
    }
    world = {};
    world.mission = true;
    CHECK(Noclip{}.start(host) == ToolResult::in_mission && everything_back());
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
    api.invoke_native = [](void*, std::uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    const vise::Host host(&api);
    test_flying(host);
    test_landing(host);
    test_endings(host);
    std::puts("noclip tests passed");
}
