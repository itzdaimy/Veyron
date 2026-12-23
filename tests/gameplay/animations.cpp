#include "gameplay/player/animations/catalog/animations.hpp"
#include "gameplay/player/animations/performer.hpp"
#include "world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;

static void test_catalog()
{
    std::set<std::uint32_t> scenarios;
    std::size_t total = 0;
    for (std::size_t kind = 0; kind < animations::kind_names.size(); ++kind) {
        const auto list = animations::of(static_cast<animations::Kind>(kind));
        CHECK(!list.empty() && list.size() < 256);
        total += list.size();
        std::set<std::string_view> names;
        for (const auto& animation : list) {
            CHECK(names.insert(animation.name).second);
            CHECK(animation.scenario && scenarios.insert(animation.scenario).second);
        }
    }
    CHECK(total == animations::all().size());

    std::array<std::uint16_t, 50> found{};
    CHECK(animations::search("", found) == 0 && animations::search("  ", found) == 0);
    CHECK(animations::search("TWERK", found) == 4);
    CHECK(animations::search("phone selfie", found) == 2);
    CHECK(animations::search("sit", found) == found.size());
    CHECK(animations::search("banshee", found) == 0);
}

static void test_performer(vise::Host host)
{
    const auto scenario = animations::of(animations::Kind::dance)[0].scenario;
    world = {};
    Performer performer;
    CHECK(performer.stop(host) == ToolResult::not_performing);
    world.in_vehicle = true;
    CHECK(performer.play(host, scenario, 1000) == ToolResult::on_foot_only);
    world.in_vehicle = false;
    world.mission = true;
    CHECK(performer.play(host, scenario, 1000) == ToolResult::in_mission && !performer.active());
    world.mission = false;
    world.airborne = true;
    CHECK(performer.play(host, scenario, 1000) == ToolResult::unavailable && !world.scenario);
    world.airborne = false;

    CHECK(performer.play(host, scenario, 1000) == ToolResult::performing && world.scenario == scenario);
    performer.update(host, true, 1500);
    CHECK(performer.active() && world.scenario);
    performer.update(host, false, 2500);
    CHECK(performer.active() && world.scenario);
    performer.update(host, true, 2510);
    CHECK(!performer.active() && !world.scenario);

    performer.play(host, scenario, 3000);
    CHECK(performer.stop(host) == ToolResult::animation_stopped && !world.scenario && !performer.active());
    performer.play(host, scenario, 4000);
    world.mission = true;
    performer.update(host, false, 4300);
    CHECK(!performer.active() && !world.scenario);
    world.mission = false;
    performer.play(host, scenario, 5000);
    world.in_vehicle = true;
    performer.update(host, false, 5300);
    CHECK(!performer.active() && world.scenario);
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
    test_catalog();
    test_performer(vise::Host(&api));
    std::puts("animation tests passed");
}
