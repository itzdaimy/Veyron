#include "gameplay/camera/free_camera.hpp"
#include "gameplay/tools.hpp"
#include "gameplay/world/effects.hpp"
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

static bool near_to(float a, float b)
{
    return std::fabs(a - b) < 0.02f;
}

static bool everything_back()
{
    return !world.filming && world.cameras.empty() && world.frozen.empty() && !world.focused;
}

static void test_flight()
{
    Flight flight;
    flight.begin({{0, 0, 10}, {0, 0.4f, 0}, 60});
    CHECK(flight.view().rotation.y == 0);
    for (int i = 0; i < 120; ++i)
        flight.move({.forward = 1}, CameraSpeed::normal, frame);
    const auto north = flight.view().position;
    CHECK(near_to(north.x, 0) && near_to(north.z, 10) && north.y > 27 && north.y < 30);
    for (int i = 0; i < 60; ++i)
        flight.move({}, CameraSpeed::normal, frame);
    const auto rest = flight.view().position;
    flight.move({}, CameraSpeed::normal, frame);
    CHECK(rest.y < 30.1f && near_to(flight.view().position.y, rest.y));

    for (int i = 0; i < 600; ++i)
        flight.move({.look_up = 1, .zoom = 1, .tilt = 1}, CameraSpeed::normal, frame);
    CHECK(near_to(flight.view().rotation.x, 1.5f) && flight.view().fov == 20);
    CHECK(std::fabs(flight.view().rotation.y) <= 3.1416f);
    flight.move({.forward = 1}, CameraSpeed::normal, NAN);
    flight.move({.zoom = -1}, CameraSpeed::normal, 900);
    CHECK(near_to(flight.view().fov, 23.5f) && std::isfinite(flight.view().position.x));

    const auto distance = [](const Steering& steering, CameraSpeed speed) {
        Flight moving;
        moving.begin({});
        for (int i = 0; i < 60; ++i)
            moving.move(steering, speed, frame);
        const auto& at = moving.view().position;
        return std::hypot(at.x, at.y, at.z);
    };
    const float straight = distance({.forward = 1}, CameraSpeed::slow);
    CHECK(near_to(distance({.forward = 1, .right = 1, .up = 1}, CameraSpeed::slow), straight));
    CHECK(distance({.forward = 1, .fast = true}, CameraSpeed::slow) > 2.9f * straight);
    CHECK(distance({.forward = 1}, CameraSpeed::very_fast) > 24 * straight);
}

static void test_endings(vise::Host host)
{
    const std::pair<std::function<void(FreeCamera&)>, ToolResult> endings[] = {
        {[&](FreeCamera& camera) { camera.stop(host); }, ToolResult::none},
        {[](FreeCamera&) { world.mission = true; }, ToolResult::in_mission},
        {[](FreeCamera&) { world.alive = false; }, ToolResult::no_player},
        {[](FreeCamera&) { world.switching = true; }, ToolResult::camera_stopped},
        {[](FreeCamera&) { world.cameras.clear(); }, ToolResult::camera_stopped},
        {[](FreeCamera&) { world.in_vehicle = false; }, ToolResult::camera_stopped},
        {[](FreeCamera&) { world.former = world.player; world.player = {43, 0x4321}; }, ToolResult::camera_stopped},
    };
    for (const auto& [end, expected] : endings) {
        world = {};
        world.in_vehicle = true;
        world.car_velocity = {12, 5, 0};
        FreeCamera camera;
        CHECK(camera.start(host, {}, 1000) == ToolResult::none && camera.active() && world.focused == false);
        CHECK(world.frozen.contains(world.vehicle.lo) && !world.frozen.contains(world.player.lo));
        world.car_velocity = {};
        for (int i = 1; i < 60; ++i)
            CHECK(camera.update(host, {}, {.forward = 1}, frame, 1000 + i * 16) == ToolResult::none);
        CHECK(world.focused && world.filming && camera.position().y > 25);
        end(camera);
        CHECK(camera.update(host, {}, {}, frame, 2000) == expected && !camera.active());
        CHECK(everything_back() && world.car_velocity.x == 12 && camera.stop(host) == ToolResult::no_camera);
    }
}

static void test_settings(vise::Host host)
{
    world = {};
    FreeCamera camera;
    CameraOptions options{CameraSpeed::slow, 50};
    camera.start(host, options, 0);
    camera.update(host, options, {}, frame, 16);
    CHECK(world.cameras.at(0).fov == 50 && near_to(world.cameras.at(0).at.x, 8));
    CHECK(world.frozen.contains(world.player.lo));
    for (int i = 0; i < 30; ++i)
        camera.update(host, options, {.zoom = 1}, frame, 32);
    CHECK(near_to(world.cameras.at(0).fov, 32.5f));
    options.fov = 90;
    camera.update(host, options, {}, frame, 48);
    CHECK(world.cameras.at(0).fov == 90);

    const float yaw = world.cameras.at(0).rotation.z;
    world.mouse_x = 0.5f;
    camera.update(host, options, {}, frame, 60);
    CHECK(world.cameras.at(0).rotation.z == yaw);
    camera.update(host, options, {.mouse = true}, frame, 64);
    CHECK(world.cameras.at(0).rotation.z < yaw);
    camera.update(host, options, {.turn = -1}, frame, 80);
    CHECK(world.cameras.at(0).rotation.z >= yaw - 0.02f);
    camera.stop(host);
    CHECK(everything_back() && world.velocity.x == 0);

    world.mission = true;
    CHECK(camera.start(host, options, 0) == ToolResult::in_mission && everything_back());
}

static void test_no_picture(vise::Host host)
{
    world = {};
    world.camera_draws = false;
    FreeCamera camera;
    camera.start(host, {}, 0);
    ToolResult result = ToolResult::none;
    std::uint64_t now = 0;
    while (result == ToolResult::none && now < 2000)
        result = camera.update(host, {}, {.forward = 1}, frame, now += 16);
    CHECK(result == ToolResult::camera_refused && now >= 500 && now < 540);
    CHECK(world.cameras_made == 2 && everything_back() && !camera.active());

    world = {};
    world.refused_camera = vise::game::joaat32("DEFAULT_SCRIPTED_CAMERA");
    camera.start(host, {}, 0);
    for (now = 0; now < 1000; now += 16)
        CHECK(camera.update(host, {}, {}, frame, now) == ToolResult::none);
    CHECK(camera.active() && world.filming && world.cameras.size() == 1);
    camera.stop(host);
}

static void test_world_speed(vise::Host host)
{
    world = {};
    WorldEffects effects;
    WorldOptions slow{.speed = 50};
    WorldOptions frozen{.speed = frozen_world_speed};
    effects.update(host, slow, 0, 0);
    effects.update(host, frozen, 0, 16);
    CHECK(near_to(world.game_speed, 0.01f));
    effects.update(host, slow, 0, 32);
    CHECK(world.game_speed == 0.5f);
    effects.update(host, frozen, 0, 48);
    world.alive = false;
    effects.update(host, {}, 0, 64);
    CHECK(world.game_speed == 1);
}

static void test_landing(vise::Host host)
{
    world = {};
    world.scene_loaded = true;
    world.ground = 4.f;
    Gameplay gameplay;
    CHECK(gameplay.land_below(host, {500, 600, 80}, 0) == ToolResult::checking);
    ToolResult result = ToolResult::checking;
    for (std::uint64_t now = 16; result == ToolResult::checking && now < 10000; now += 16)
        result = gameplay.update(host, now);
    CHECK(result == ToolResult::teleported && world.position.x == 500 && near_to(world.position.z, 4.6f));
    world.mission = true;
    CHECK(gameplay.land_below(host, {}, 0) == ToolResult::in_mission);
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
    api.log = [](void*, vise_log_level_t, vise_str_view_t) {};
    api.invoke_native = [](void*, uint64_t hash, vise_native_ctx_v1* call) { return world.invoke(hash, *call); };
    const vise::Host host(&api);
    test_flight();
    test_endings(host);
    test_settings(host);
    test_no_picture(host);
    test_world_speed(host);
    test_landing(host);
    std::puts("camera tests passed");
}
