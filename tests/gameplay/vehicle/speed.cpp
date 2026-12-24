#include "gameplay/vehicle/speed/options.hpp"
#include "gameplay/vehicle/speed/speed.hpp"
#include "../world.hpp"

#include <cmath>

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

    SpeedReader reader;
    world.speed = 20;
    CHECK(!reader.read(host, 0));
    world.in_vehicle = true;
    CHECK(reader.read(host, 10) == 20.f);
    world.speed = 40;
    std::uint64_t now = 10;
    for (int i = 0; i < 60; ++i) {
        now += 16;
        world.game_time += 16;
        const auto speed = reader.read(host, now);
        CHECK(speed && *speed > 20 && *speed <= 40);
    }
    CHECK(std::abs(*reader.read(host, now) - 40) < 0.1f);
    CHECK(reader.read(host, now + 200) && !reader.read(host, now + 300));
    world.game_time += 16;
    CHECK(reader.read(host, now + 310));
    world.speed = 9000;
    CHECK(!reader.read(host, now + 320));
    world.speed = 5;
    world.alive = false;
    CHECK(!reader.read(host, now + 330));
    world.alive = true;
    CHECK(reader.read(host, now + 340) == 5.f);
    world.in_vehicle = false;
    CHECK(!reader.read(host, now + 350));
    CHECK(std::lround(in_unit(50, SpeedUnit::kmh)) == 180 && std::lround(in_unit(50, SpeedUnit::mph)) == 112);
    std::puts("speed tests passed");
}
