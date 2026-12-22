#include "gameplay/toggles.hpp"
#include "world.hpp"

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

int main()
{
    using namespace veyron;
    using namespace vise::natives;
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
    const auto god = bit(Toggle::god_mode);
    const auto never = bit(Toggle::never_wanted);
    const auto stamina = bit(Toggle::infinite_stamina);
    const auto car_god = bit(Toggle::vehicle_god_mode);
    const auto flip = bit(Toggle::auto_flip);

    Toggles toggles;
    toggles.update(host, 0, 0);
    CHECK(world.calls == 0);

    toggles.update(host, god, 0);
    CHECK(world.invincible.contains(world.player.lo) && !world.stances && toggles.applied() == god);
    const int calls = world.calls;
    toggles.update(host, god, 100);
    CHECK(world.calls == calls);
    world.invincible.clear();
    toggles.update(host, god, 250);
    CHECK(world.invincible.contains(world.player.lo));
    toggles.update(host, 0, 260);
    CHECK(world.invincible.empty() && world.stances == 1 && !toggles.applied());
    const int idle = world.calls;
    toggles.update(host, 0, 600);
    CHECK(world.calls == idle);

    world = {};
    toggles = {};
    toggles.update(host, god | stamina, 0);
    CHECK(world.stamina.contains(world.player.lo) && world.invincible.contains(world.player.lo));
    world.former = world.player;
    world.player = {43, 0x4321};
    toggles.update(host, god | stamina, 250);
    CHECK(!world.stamina.contains(world.former.lo) && !world.invincible.contains(world.former.lo));
    CHECK(world.stamina.contains(world.player.lo) && world.invincible.contains(world.player.lo));
    toggles.update(host, 0, 500);
    CHECK(world.stamina.empty() && world.invincible.empty() && !toggles.applied());

    world = {};
    toggles = {};
    const auto looks = static_cast<ToggleSet>(bit(Toggle::invisible) | bit(Toggle::no_ragdoll) |
                                              bit(Toggle::cops_ignore) | bit(Toggle::everyone_ignore));
    const auto marked = [&](vise::NativeHandle ped) {
        return world.faded.contains(ped.lo) && world.steady.contains(ped.lo) && world.unseen.contains(ped.lo) &&
               world.unnoticed.contains(ped.lo);
    };
    toggles.update(host, looks, 0);
    CHECK(marked(world.player) && toggles.applied() == looks);
    toggles.update(host, looks, 16);
    toggles.update(host, looks, 32);
    CHECK(world.blocks == 3);
    world.former = world.player;
    world.player = {43, 0x4321};
    toggles.update(host, looks, 250);
    CHECK(marked(world.player) && world.faded.size() == 1 && world.steady.size() == 1 &&
          world.unseen.size() == 1 && world.unnoticed.size() == 1);
    toggles.update(host, 0, 500);
    CHECK(world.faded.empty() && world.steady.empty() && world.unseen.empty() && world.unnoticed.empty());

    world = {};
    toggles = {};
    const auto refills = static_cast<ToggleSet>(bit(Toggle::infinite_focus) | bit(Toggle::infinite_breath));
    world.focus_unlocked = false;
    toggles.update(host, refills, 0);
    CHECK(world.focus == 20 && world.breath == 100 && !toggles.applied());
    world.focus_unlocked = true;
    toggles.update(host, refills, 250);
    CHECK(world.focus == 100);
    const int refilled = world.calls;
    toggles.update(host, bit(Toggle::super_jump), 500);
    CHECK(world.calls == refilled);

    world = {};
    toggles = {};
    world.alive = false;
    toggles.update(host, god, 0);
    CHECK(world.invincible.empty() && !toggles.applied());
    world.alive = true;
    toggles.update(host, god, 250);
    CHECK(world.invincible.contains(world.player.lo));

    world = {};
    toggles = {};
    world.max_wanted = 6;
    toggles.update(host, never, 0);
    CHECK(world.max_wanted == 0 && world.wanted == 0 && world.clears == 1);
    toggles.update(host, never, 250);
    CHECK(world.clears == 1);
    world.wanted = 2;
    toggles.update(host, never, 500);
    CHECK(world.wanted == 0 && world.clears == 2);
    toggles.update(host, 0, 750);
    CHECK(world.max_wanted == 6 && !toggles.applied());
    world.max_wanted = 0;
    toggles.update(host, never, 1000);
    toggles.update(host, 0, 1250);
    CHECK(world.max_wanted == 5);
    world.max_wanted = 3;
    world.empty = PLAYER::GET_MAX_WANTED_LEVEL;
    toggles.update(host, never, 1500);
    world.empty = 0;
    toggles.update(host, 0, 1750);
    CHECK(world.max_wanted == 5);

    world = {};
    toggles = {};
    toggles.update(host, car_god, 0);
    CHECK(world.invincible.empty() && !toggles.applied() && !world.repairs);
    world.in_vehicle = true;
    world.vehicle_health = 1.f;
    const auto protected_car = [&] {
        const auto car = world.vehicle.lo;
        return world.invincible.contains(car) && world.burst_proof.contains(car) && world.strong.contains(car) &&
               world.dent_proof.contains(car) && world.rigid.contains(car) && world.shielded.contains(car);
    };
    const auto bare_car = [&] {
        return world.invincible.empty() && world.burst_proof.empty() && world.strong.empty() &&
               world.dent_proof.empty() && world.rigid.empty() && world.shielded.empty();
    };
    toggles.update(host, car_god, 250);
    CHECK(protected_car() && world.repairs == 1 && world.health == 3 && toggles.applied() == car_god);
    CHECK(world.tyres == 255);
    world.strong.clear();
    toggles.update(host, car_god, 500);
    CHECK(world.strong.empty() && world.repairs == 1);
    world.invincible.clear();
    toggles.update(host, car_god, 750);
    CHECK(protected_car() && world.repairs == 1);
    world.vehicle_deformation = 0.15f;
    toggles.update(host, car_god, 1000);
    CHECK(protected_car() && !world.vehicle_deformation && world.repairs == 2);
    world.broken_vehicle_parts = 1;
    toggles.update(host, car_god, 1250);
    CHECK(!world.broken_vehicle_parts && world.repairs == 3);

    world.vehicle_collided = true;
    toggles.update(host, car_god, 1300);
    world.vehicle_collided = false;
    toggles.update(host, car_god, 1400);
    CHECK(world.repairs == 3);
    toggles.update(host, car_god, 1500);
    CHECK(protected_car() && world.repairs == 4);
    toggles.update(host, car_god, 1750);
    CHECK(world.repairs == 4);

    world.vehicle_health = 0.8f;
    toggles.update(host, car_god, 2000);
    CHECK(protected_car() && world.vehicle_health == 1.f && world.repairs == 5);
    world.in_vehicle = false;
    toggles.update(host, car_god, 2250);
    CHECK(bare_car() && !toggles.applied() && world.repairs == 5);
    world.in_vehicle = true;
    world.failure = VEHICLE::SET_VEHICLE_FIXED;
    toggles.update(host, car_god, 2500);
    CHECK(protected_car() && world.repairs == 5);
    world.failure = 0;
    toggles.update(host, car_god, 2750);
    CHECK(protected_car() && world.repairs == 6);
    toggles.update(host, 0, 2800);
    CHECK(bare_car());

    world.failure = VEHICLE::SET_VEHICLE_STRONG;
    toggles.update(host, car_god, 2850);
    CHECK(world.invincible.contains(world.vehicle.lo) && !toggles.applied());
    world.failure = 0;
    toggles.update(host, 0, 2900);
    CHECK(bare_car() && !toggles.applied());
    world.exists = false;
    toggles.update(host, car_god, 2950);
    CHECK(world.invincible.empty() && !toggles.applied());

    world = {};
    toggles = {};
    world.in_vehicle = true;
    world.upside_down = true;
    world.speed = 6;
    toggles.update(host, flip, 0);
    toggles.update(host, flip, 1500);
    CHECK(!world.flips);
    world.speed = 0.5f;
    toggles.update(host, flip, 1750);
    toggles.update(host, flip, 2000);
    CHECK(!world.flips);
    toggles.update(host, flip, 2750);
    CHECK(world.flips == 1 && !world.upside_down);
    world.upside_down = true;
    toggles.update(host, flip, 3000);
    world.upside_down = false;
    toggles.update(host, flip, 3250);
    world.upside_down = true;
    toggles.update(host, flip, 3500);
    toggles.update(host, flip, 4250);
    CHECK(world.flips == 1);
    toggles.update(host, flip, 4500);
    CHECK(world.flips == 2);
}
