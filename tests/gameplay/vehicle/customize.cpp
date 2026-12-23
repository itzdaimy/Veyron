#include "gameplay/vehicle/customize/appearance.hpp"
#include "gameplay/vehicle/customize/lights.hpp"
#include "../world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;

static void test_lights(vise::Host host)
{
    world = {};
    Lights lights;
    CHECK(lights.flip(host, Light::siren, 0) == ToolResult::no_vehicle && !lights.shown());
    world.in_vehicle = true;
    CHECK(lights.flip(host, Light::high_beams, 0) == ToolResult::none);
    CHECK(world.headlights == 2 && world.full_beam);
    CHECK(lights.shown() == (bit(Light::headlights) | bit(Light::high_beams)));
    lights.flip(host, Light::headlights, 0);
    CHECK(world.headlights == 1 && !world.full_beam && !lights.shown());

    lights.flip(host, Light::left_indicator, 0);
    lights.flip(host, Light::right_indicator, 0);
    CHECK(!world.left_indicator && world.right_indicator && lights.shown() == bit(Light::right_indicator));
    lights.flip(host, Light::hazards, 1000);
    CHECK(world.left_indicator && world.right_indicator && world.light_groups.size() == 2);
    CHECK(lights.shown() == bit(Light::hazards) && world.hazard_calls == 1);
    lights.update(host, 1400);
    CHECK(world.hazard_calls == 1);
    lights.update(host, 1500);
    CHECK(world.hazard_calls == 2);
    world.in_vehicle = false;
    lights.update(host, 2000);
    CHECK(world.hazard_calls == 2 && !lights.shown());
    world.in_vehicle = true;
    lights.update(host, 2500);
    CHECK(lights.shown() == bit(Light::hazards));
    lights.flip(host, Light::hazards, 2600);
    CHECK(world.light_groups.empty() && !world.left_indicator && !world.right_indicator && !lights.shown());

    lights.flip(host, Light::siren, 3000);
    lights.flip(host, Light::muted_siren, 3000);
    CHECK(world.siren && world.muted_siren);
    world.failure = vise::natives::VEHICLE::SET_VEHICLE_SIREN;
    CHECK(lights.flip(host, Light::siren, 3000) == ToolResult::unavailable && (lights.shown() & bit(Light::siren)));
    world.failure = 0;
    world.mission = true;
    CHECK(lights.flip(host, Light::siren, 3000) == ToolResult::in_mission);
}

static void test_appearance(vise::Host host)
{
    world = {};
    const vise::game::NativeInvoker game(host);
    CHECK(dirt_level(host) == unknown_dirt && set_dirt(game, world.player, 3) == ToolResult::no_vehicle);
    CHECK(randomize_plate(game, world.player) == ToolResult::no_vehicle);
    world.in_vehicle = true;
    CHECK(dirt_level(host) == 4);
    CHECK(set_dirt(game, world.player, 10) == ToolResult::none && world.dirt == 1 && dirt_level(host) == dirtiest);
    CHECK(set_dirt(game, world.player, 0) == ToolResult::none && world.dirt == 0);
    CHECK(randomize_plate(game, world.player) == ToolResult::plate_changed && world.plates == 1);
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
    test_lights(host);
    test_appearance(host);
    std::puts("customize tests passed");
}
