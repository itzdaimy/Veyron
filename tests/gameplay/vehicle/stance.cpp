#include "gameplay/vehicle/customize/stance/stance.hpp"
#include "../world.hpp"

#include <windows.h>

#include <cmath>
#include <cstring>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static constexpr std::size_t place_offset = 0xC60 + 0x90;
static constexpr vise::NativeHandle second_car{80, 0x5680};

static test::World world;
static bool broken = false;

struct FakeCar {
    std::array<std::uint8_t, 0x100> vehicle{}, axles{};
    std::array<std::array<std::uint8_t, 0x1200>, 4> wheels{};
    std::array<std::array<std::uint8_t, 0x50>, 4> suspensions{};
    std::array<std::uint8_t, 0xA0> info{};
    std::array<float, 4> shown{};
};

static std::array<FakeCar, 2> cars;

template <typename Value, std::size_t Size>
static void put(std::array<std::uint8_t, Size>& memory, std::size_t offset, Value value)
{
    std::memcpy(memory.data() + offset, &value, sizeof(value));
}

template <typename Memory>
static std::uintptr_t address(const Memory& memory)
{
    return reinterpret_cast<std::uintptr_t>(memory.data());
}

static float number(std::uintptr_t at)
{
    float value = 0;
    std::memcpy(&value, reinterpret_cast<const void*>(at), sizeof(value));
    return value;
}

static float height(int car, int wheel) { return number(address(cars[car].suspensions[wheel]) + 0x48); }
static float sideways(int car, int wheel) { return number(address(cars[car].wheels[wheel]) + place_offset); }
static float tilt(int car, int wheel) { return number(address(cars[car].wheels[wheel]) + place_offset - 0x28); }
static bool near_to(float a, float b) { return std::fabs(a - b) < 1e-4f; }

static void reset()
{
    world = {};
    world.cars.insert(second_car.lo);
    broken = false;
    for (std::size_t c = 0; c < cars.size(); ++c) {
        auto& car = cars[c];
        car = {};
        put(car.vehicle, 0x9C, static_cast<std::uint32_t>(c + 7));
        put(car.axles, 0x94, 4u);
        put(car.info, 0x9C, 0.3f);
        for (std::size_t i = 0; i < 4; ++i) {
            auto& wheel = car.wheels[i];
            put(wheel, 0x1160, address(car.vehicle));
            put(wheel, 0x1180, address(car.suspensions[i]));
            put(wheel, 0xC08, std::uintptr_t{1});
            put(wheel, 0xC10, 7u);
            put(wheel, 0xC14, 2u);
            put(wheel, 0x1010, 1u);
            put(wheel, place_offset, i % 2 ? 0.8f : -0.8f);
            for (std::size_t row = 0; row < 3; ++row)
                put(wheel, place_offset - 0x30 + row * 20, 1.f);
            put(car.suspensions[i], 0x08, address(car.info));
            put(car.suspensions[i], 0x48, 0.05f);
        }
    }
}

static const WheelFunctions functions{
    [](const vise::NativeHandle* handle) -> std::uintptr_t {
        if (broken)
            RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        return *handle == world.vehicle ? address(cars[0].vehicle) : *handle == second_car ? address(cars[1].vehicle) : 0;
    },
    [](std::uint32_t id) -> std::uintptr_t { return id == 7 || id == 8 ? address(cars[id - 7].axles) : 0; },
    [](void* axles, std::uint32_t bone) -> std::uintptr_t {
        const auto& car = axles == cars[0].axles.data() ? cars[0] : cars[1];
        CHECK(bone >= 30 && bone < 34);
        return address(car.wheels[bone - 30]);
    },
    [](std::uintptr_t suspension, float value) { std::memcpy(reinterpret_cast<void*>(suspension + 0x48), &value, 4); },
    [](std::uintptr_t rig, float value) {
        for (auto& car : cars) {
            for (std::size_t i = 0; i < 4; ++i) {
                if (rig == address(car.wheels[i]) + 0xC00)
                    car.shown[i] = value;
            }
        }
    }
};

static void test_changes(vise::Host host)
{
    reset();
    StanceKeeper keeper{Wheels(functions)};
    CHECK(keeper.set(host, world.vehicle, {}, 0) == ToolResult::none && height(0, 0) == 0.05f);
    const Stance low{-40, -20, -10, 0, 100, 0};
    for (int i = 0; i < 20; ++i)
        CHECK(keeper.set(host, world.vehicle, low, i * 16) == ToolResult::none);
    CHECK(near_to(height(0, 0), 0.01f) && near_to(height(0, 3), 0.03f) && near_to(cars[0].shown[0], 0.31f));
    CHECK(near_to(sideways(0, 0), -0.85f) && near_to(sideways(0, 1), 0.85f) && near_to(sideways(0, 2), -0.8f));
    CHECK(near_to(std::fabs(tilt(0, 0)), std::sin(10 * 3.14159265f / 180)) && near_to(tilt(0, 0), -tilt(0, 1)));
    CHECK(tilt(0, 2) == 0 && (cars[0].wheels[0][0x1199] & 8) && keeper.of(world.vehicle) == low);

    put(cars[0].suspensions[0], 0x48, 0.05f);
    keeper.update(host, 400);
    CHECK(height(0, 0) == 0.05f);
    keeper.update(host, 5000);
    CHECK(near_to(height(0, 0), 0.01f));

    CHECK(keeper.set(host, second_car, low, 5000) == ToolResult::none);
    CHECK(height(0, 0) == 0.05f && sideways(0, 0) == -0.8f && tilt(0, 0) == 0);
    CHECK(near_to(height(1, 0), 0.01f) && keeper.of(world.vehicle) == Stance{} && keeper.of(second_car) == low);
    CHECK(keeper.set(host, second_car, {}, 5100) == ToolResult::none);
    CHECK(height(1, 0) == 0.05f && sideways(1, 1) == 0.8f && tilt(1, 1) == 0);

    keeper.set(host, second_car, low, 5200);
    world.deleted.insert(second_car.lo);
    keeper.update(host, 9000);
    CHECK(keeper.of(second_car) == Stance{});
}

static void test_refusals(vise::Host host)
{
    reset();
    StanceKeeper keeper{Wheels(functions)};
    const Stance low{-40, -40, 0, 0, 0, 0};
    put(cars[0].axles, 0x94, 2u);
    CHECK(keeper.set(host, world.vehicle, low, 0) == ToolResult::needs_four_wheels);
    put(cars[0].axles, 0x94, 4u);
    put(cars[0].axles, 0x10, 1u);
    CHECK(keeper.set(host, world.vehicle, low, 0) == ToolResult::stance_lowered);
    put(cars[0].axles, 0x10, 0u);
    put(cars[0].wheels[2], place_offset, 90.f);
    CHECK(keeper.set(host, world.vehicle, low, 0) == ToolResult::stance_refused && height(0, 0) == 0.05f);
    put(cars[0].wheels[2], place_offset, -0.8f);
    CHECK(keeper.set(host, world.vehicle, {-9000, 0, 0, 0, 0, 0}, 0) == ToolResult::none);
    CHECK(near_to(height(0, 0), -0.07f));
    broken = true;
    CHECK(keeper.set(host, world.vehicle, low, 0) == ToolResult::stance_off);
    CHECK(keeper.problem(host) == ToolResult::stance_off);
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
    test_changes(host);
    test_refusals(host);
    std::puts("stance tests passed");
}
