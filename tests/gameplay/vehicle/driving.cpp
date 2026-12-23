#include "gameplay/vehicle/autopilot/autopilot.hpp"
#include "gameplay/vehicle/catalog/vehicles.hpp"
#include "gameplay/vehicle/tuning/tuning.hpp"
#include "../world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;
using Task = test::World::Task;

static test::World world;

static void test_tuning(vise::Host host)
{
    world = {};
    Tuning tuning;
    tuning.update(host, {}, 0, 1000);
    CHECK(!world.calls);
    tuning.update(host, {300, 50}, bit(Toggle::drift_mode), 1010);
    CHECK(world.power == 1);
    world.in_vehicle = true;
    tuning.update(host, {300, 50}, bit(Toggle::drift_mode), 1300);
    CHECK(world.power == 3 && world.top_speed == 50 && world.drifting);
    world.power = 1;
    tuning.update(host, {300, 50}, bit(Toggle::drift_mode), 1310);
    CHECK(world.power == 3);
    tuning.update(host, {300, 0}, 0, 1320);
    CHECK(world.power == 3 && world.top_speed == 0 && !world.drifting);
    world.in_vehicle = false;
    tuning.update(host, {300, 0}, 0, 1600);
    CHECK(world.power == 1);
    world.in_vehicle = true;
    tuning.update(host, {500, 100}, 0, 1610);
    tuning.update(host, {}, 0, 1620);
    CHECK(world.power == 1 && world.top_speed == 0);
    const int calls = world.calls;
    tuning.update(host, {}, 0, 3000);
    CHECK(world.calls == calls);
}

static void test_extras(vise::Host host)
{
    constexpr auto nitrous = bit(Toggle::nitrous);
    constexpr auto tires = bit(Toggle::bulletproof_tires);
    constexpr auto fuel = bit(Toggle::infinite_fuel);
    constexpr auto god = bit(Toggle::vehicle_god_mode);
    const auto car = test::World{}.vehicle.lo;
    world = {};
    world.in_vehicle = true;
    Tuning tuning;
    tuning.update(host, {}, nitrous | tires | fuel, 1000);
    CHECK(world.boost_part && world.burst_proof.contains(car) && world.lowest_fuel == 1);
    tuning.update(host, {}, nitrous | tires | fuel, 1250);
    CHECK(world.nitrous == 1 && world.tank == 0);
    world.lowest_fuel = 0;
    tuning.update(host, {}, nitrous | tires | fuel, 1500);
    CHECK(world.lowest_fuel == 0);
    tuning.update(host, {}, nitrous | tires | fuel, 6000);
    CHECK(world.lowest_fuel == 1);
    tuning.update(host, {}, tires | god, 6010);
    CHECK(!world.boost_part && world.lowest_fuel == 0 && world.burst_proof.contains(car));
    tuning.update(host, {}, god, 6020);
    CHECK(world.burst_proof.contains(car));
    tuning.update(host, {}, tires, 6030);
    CHECK(world.burst_proof.contains(car));
    world.in_vehicle = false;
    tuning.update(host, {}, tires, 6300);
    CHECK(world.burst_proof.empty());

    world = {};
    world.in_vehicle = true;
    world.parts_fit = false;
    tuning = {};
    for (std::uint64_t now = 1000; now <= 2250; now += 250)
        tuning.update(host, {}, nitrous, now);
    CHECK(world.tank == 100 && world.nitrous == 1);
    tuning.update(host, {}, 0, 2300);
    CHECK(world.tank == 0);
}

static void drive_away(Autopilot& autopilot, vise::Host host)
{
    world = {};
    world.in_vehicle = true;
    world.waypoint = true;
    world.position = {0, 0, 5};
    world.waypoint_at = {0, 1000, 0};
    world.road = vise::Vec3{10, 990, 4};
    CHECK(autopilot.start(host, {}, 1000) == ToolResult::driving && autopilot.active());
    CHECK(world.task == Task::route && world.driving_flags == (786603u | 0x4000000u));
    world.speed = 20;
}

static void test_refusals(vise::Host host)
{
    world = {};
    Autopilot autopilot;
    CHECK(autopilot.start(host, {}, 0) == ToolResult::no_vehicle);
    world.in_vehicle = true;
    CHECK(autopilot.start(host, {}, 0) == ToolResult::no_waypoint);
    world.waypoint = true;
    world.waypoint_at = {500, 500, 0};
    world.passenger = true;
    CHECK(autopilot.start(host, {}, 0) == ToolResult::not_driving);
    world.passenger = false;
    for (const auto& vehicle : catalog::vehicles()) {
        if (catalog::classes()[vehicle.type].label == "Helicopters")
            world.model = vehicle.hash;
    }
    CHECK(autopilot.start(host, {}, 0) == ToolResult::cars_only);
    world.model = 1;
    world.mission = true;
    CHECK(autopilot.start(host, {}, 0) == ToolResult::in_mission && !autopilot.active() && !world.tasks);
}

static void test_arrival(vise::Host host)
{
    Autopilot autopilot;
    drive_away(autopilot, host);
    CHECK(autopilot.update(host, {}, false, 1300) == ToolResult::none);
    CHECK(std::abs(world.cruise - 80 / 3.6f) < 0.01f);
    autopilot.update(host, {DriveStyle::fast, 120}, false, 1600);
    CHECK((world.driving_flags & 0xFFFFFF) == 786468u && std::abs(world.cruise - 120 / 3.6f) < 0.01f);
    world.position.y = 930;
    autopilot.update(host, {DriveStyle::fast, 120}, false, 1900);
    CHECK(std::abs(world.cruise - 40 / 3.6f) < 0.01f);
    world.waypoint = false;
    world.position.y = 940;
    autopilot.update(host, {DriveStyle::fast, 120}, false, 2200);
    CHECK(world.task == Task::none && autopilot.active());
    auto result = ToolResult::none;
    std::uint64_t now = 2200;
    while (result == ToolResult::none && now < 9000)
        result = autopilot.update(host, {}, false, now += 100);
    CHECK(result == ToolResult::arrived && world.speed == 0 && !autopilot.active());
}

static void test_taking_over(vise::Host host)
{
    Autopilot autopilot;
    drive_away(autopilot, host);
    CHECK(autopilot.update(host, {}, true, 1500) == ToolResult::none && autopilot.active());
    CHECK(autopilot.update(host, {}, true, 2100) == ToolResult::took_over);
    CHECK(!autopilot.active() && world.task == Task::none);
    drive_away(autopilot, host);
    world.waypoint = false;
    CHECK(autopilot.update(host, {}, false, 1300) == ToolResult::waypoint_gone);
    drive_away(autopilot, host);
    world.in_vehicle = false;
    world.passenger = true;
    CHECK(autopilot.update(host, {}, false, 1300) == ToolResult::left_seat);
    drive_away(autopilot, host);
    world.mission = true;
    CHECK(autopilot.update(host, {}, false, 1300) == ToolResult::in_mission && !autopilot.active());
}

static void test_recovery(vise::Host host)
{
    Autopilot autopilot;
    drive_away(autopilot, host);
    std::uint64_t now = 1000;
    while (world.task == Task::route && now < 60000)
        autopilot.update(host, {}, false, now += 250);
    CHECK(world.task == Task::road && now >= 46000 && now < 48000);
    world.waypoint_at = {0, -1000, 0};
    autopilot.update(host, {}, false, now += 250);
    CHECK(world.task == Task::route);

    drive_away(autopilot, host);
    world.speed = 0;
    world.traffic_ahead = true;
    for (now = 1000; now < 40000; now += 250)
        CHECK(autopilot.update(host, {}, false, now) == ToolResult::none);
    CHECK(world.tasks == 1);
    world.traffic_ahead = false;
    auto result = ToolResult::none;
    bool reversed = false;
    for (; now < 400000 && result == ToolResult::none; now += 100) {
        result = autopilot.update(host, {}, false, now);
        reversed = reversed || world.speed < 0;
        if (world.speed > -1)
            world.speed = 0;
    }
    CHECK(reversed && result == ToolResult::stuck && !autopilot.active());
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
    test_tuning(host);
    test_extras(host);
    test_refusals(host);
    test_arrival(host);
    test_taking_over(host);
    test_recovery(host);
    std::puts("driving tests passed");
}
