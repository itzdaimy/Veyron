#include "gameplay/law/record/record.hpp"
#include "gameplay/toggles.hpp"
#include "gameplay/world/map/reveal.hpp"
#include "../world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

int main()
{
    using namespace veyron;
    test::World world;
    vise_host_api_v1 api{};
    api.size = sizeof(api);
    api.abi_major = VISE_ABI_MAJOR;
    api.abi_minor = VISE_ABI_MINOR;
    api.ctx = &world;
    api.query_capability = [](void*, vise_str_view_t name, int32_t* present) {
        *present = vise::view(name) == "natives";
        return VISE_OK;
    };
    api.invoke_native = [](void* ctx, uint64_t hash, vise_native_ctx_v1* call) {
        return static_cast<test::World*>(ctx)->invoke(hash, *call);
    };
    const vise::Host host(&api);
    const vise::game::NativeInvoker game(host);

    CHECK(clean_record(game, world.player) == ToolResult::record_cleaned && world.cleaned == 4 && world.wanted == 3);
    world.cleaned = 0;
    world.failure = vise::natives::LAW::_ABSOLVE_PED_FROM_WITNESSES;
    CHECK(clean_record(game, world.player) == ToolResult::unavailable && world.cleaned == 3);
    world.failure = 0;

    CHECK(read_temper(game) == Temper::violent);
    world.temper_condition = 3;
    CHECK(set_temper(game, Temper::hardened) == ToolResult::temper_set && world.temper_score == -26);
    CHECK(read_temper(game) == Temper::hardened && !world.temper_condition);
    CHECK(set_temper(game, Temper::unknown) == ToolResult::unavailable && world.temper_score == -26);
    world.apply = false;
    CHECK(set_temper(game, Temper::psycho) == ToolResult::unconfirmed);
    world.character = 0x1234;
    CHECK(read_temper(game) == Temper::unknown);
    CHECK(set_temper(game, Temper::psycho) == ToolResult::story_character_only);

    world = {};
    Toggles toggles;
    const auto on = bit(Toggle::no_crimes);
    toggles.update(host, on, 0);
    CHECK(world.unpunished.contains(world.player.lo) && world.unreported.contains(world.player.lo));
    world.unreported.clear();
    toggles.update(host, on, 10);
    CHECK(world.unreported.contains(world.player.lo));
    world.former = world.player;
    world.player = {43, 0x1234};
    toggles.update(host, on, 300);
    CHECK(!world.unpunished.contains(world.former.lo) && world.unpunished.contains(world.player.lo));
    toggles.update(host, 0, 310);
    CHECK(world.unpunished.empty() && world.unreported.empty() && !toggles.applied());

    MapReveal map;
    const auto calls = world.calls;
    CHECK(map.update(host, 0) == ToolResult::none && world.calls == calls);
    world.mission = true;
    CHECK(map.start(host, 0) == ToolResult::in_mission && !map.running());
    world.mission = false;
    CHECK(map.start(host, 0) == ToolResult::revealing_map && map.start(host, 0) == ToolResult::revealing_map);
    auto revealed = ToolResult::revealing_map;
    for (std::uint64_t tick = 1; revealed == ToolResult::revealing_map; ++tick) {
        CHECK(!world.fog_updated && map.progress() <= 100);
        revealed = map.update(host, tick);
    }
    CHECK(revealed == ToolResult::map_revealed && !map.running());
    CHECK(world.cleared_points == 573 * 733 && world.fog_updated);
    std::puts("record tests passed");
}
