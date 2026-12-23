#include "gameplay/tools.hpp"
#include "../world.hpp"

#include <cmath>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

namespace {

using namespace veyron;

test::World world;

vise_host_api_v1 make_host()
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
    return api;
}

bool near(vise::Vec3 a, vise::Vec3 b)
{
    return std::abs(a.x - b.x) < 0.01f && std::abs(a.y - b.y) < 0.01f && std::abs(a.z - b.z) < 0.01f;
}

std::uint64_t hash_of(std::string_view model)
{
    return catalog::vehicle(catalog::find_model(model))->hash;
}

void drive_and_get_out(Gameplay& gameplay, vise::Host host)
{
    world.in_vehicle = true;
    gameplay.watch(host, 1);
    gameplay.watch(host, 1001);
    world.in_vehicle = false;
}

}

int main()
{
    const auto api = make_host();
    const vise::Host host(&api);

    {
        world = {};
        Gameplay gameplay;
        CHECK(gameplay.run(host, Tool::bring_car, 0, 0) == ToolResult::no_last_car);
        CHECK(gameplay.run(host, Tool::to_my_car, 0, 0) == ToolResult::no_last_car);
        world.in_vehicle = true;
        CHECK(gameplay.run(host, Tool::bring_car, 0, 0) == ToolResult::on_foot_only);
        world.in_vehicle = false;
        world.last = world.vehicle;
        world.mission = true;
        CHECK(gameplay.run(host, Tool::bring_car, 0, 0) == ToolResult::in_mission);
        world.mission = false;
        world.driver = {55, 0x55};
        CHECK(gameplay.run(host, Tool::bring_car, 0, 0) == ToolResult::car_taken);
        CHECK(gameplay.run(host, Tool::to_my_car, 0, 0) == ToolResult::car_taken && !world.moves);
        world.driver = {};
        world.heading = 0;
        world.collision = false;
        CHECK(gameplay.run(host, Tool::bring_car, 0, 0) == ToolResult::checking && gameplay.pending());
        CHECK(near(world.position, {10, 26, 31}) && world.frozen.contains(world.vehicle.lo));
        CHECK(gameplay.update(host, 100) == ToolResult::checking);
        world.collision = true;
        CHECK(gameplay.update(host, 200) == ToolResult::car_brought && !gameplay.pending());
        CHECK(world.frozen.empty() && world.flips == 1);
        CHECK(gameplay.run(host, Tool::bring_car, 0, 300) == ToolResult::checking);
        gameplay.cancel(host);
        CHECK(world.frozen.empty() && !gameplay.pending());
    }
    {
        world = {};
        world.model = hash_of("banshee");
        Gameplay gameplay;
        drive_and_get_out(gameplay, host);
        CHECK(gameplay.last_vehicle() == catalog::find_model("banshee"));
        world.exists = false;
        CHECK(gameplay.run(host, Tool::bring_car, 0, 2000) == ToolResult::car_gone && !world.moves);
        CHECK(gameplay.run(host, Tool::to_my_car, 0, 2000) == ToolResult::car_gone);
        CHECK(gameplay.last_vehicle() == catalog::find_model("banshee"));
    }
    {
        world = {};
        const auto boats = std::find_if(catalog::classes().begin(), catalog::classes().end(),
                                        [](const auto& type) { return type.label == "Boats & Watercraft"; });
        world.model = catalog::vehicle(boats->first)->hash;
        world.heading = 0;
        world.scene_loaded = true;
        Gameplay gameplay;
        drive_and_get_out(gameplay, host);
        CHECK(gameplay.run(host, Tool::bring_car, 0, 2000) == ToolResult::go_there_instead && !world.moves);
        CHECK(gameplay.run(host, Tool::to_my_car, 0, 2000) == ToolResult::checking);
        CHECK(world.frozen.contains(world.player.lo) && gameplay.update(host, 2100) == ToolResult::checking);
        CHECK(near(world.position, {7.5f, 20, 31}));
        CHECK(gameplay.update(host, 2200) == ToolResult::teleported && world.frozen.empty());
        CHECK(gameplay.run(host, Tool::undo_teleport, 0, 2300) == ToolResult::checking);
        CHECK(gameplay.update(host, 2400) == ToolResult::checking && near(world.position, {10, 20, 30}));
        world.exists = false;
        gameplay.cancel(host);
        CHECK(gameplay.run(host, Tool::bring_car, 0, 3000) == ToolResult::go_there_instead);
    }
    std::puts("last car tests passed");
}
