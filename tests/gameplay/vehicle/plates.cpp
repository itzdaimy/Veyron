#include "game/memory/image.hpp"
#include "gameplay/vehicle/customize/plate/plate.hpp"
#include "../world.hpp"

#include <windows.h>

#include <cstring>
#include <string>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expression); \
    std::exit(1); \
} } while (false)

using namespace veyron;

static test::World world;

struct FakeGame {
    std::array<std::uint8_t, 0x100> vehicle{}, visual{};
    std::array<std::uint8_t, 0xA0> data{};
    std::array<std::uint8_t, 0x520> parts{};
    std::array<char, 9> decoded{};
    std::string shown;
    int writes = 0;
    bool loaded = true;
    bool broken = false;
};

static FakeGame fake;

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

static void reset_fake(std::string_view plate)
{
    fake = {};
    put(fake.vehicle, 0x9C, std::uint32_t{7});
    put(fake.visual, 0x08, std::uintptr_t{0xABC1});
    put(fake.data, 0x88, std::uintptr_t{1});
    std::memset(fake.data.data() + 0x80, ' ', 8);
    std::memcpy(fake.data.data() + 0x80, plate.data(), plate.size());
}

static const PlateFunctions functions{
    [](const vise::NativeHandle* handle) -> std::uintptr_t {
        CHECK(reinterpret_cast<std::uintptr_t>(handle) % 16 == 0);
        if (fake.broken)
            RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        return *handle == world.vehicle ? address(fake.vehicle) : 0;
    },
    [](std::uint32_t id) -> std::uintptr_t { return id == 7 && fake.loaded ? address(fake.visual) : 0; },
    [](std::uintptr_t owner) -> std::uintptr_t { return owner == 0xABC1 ? address(fake.data) : 0; },
    [](std::uintptr_t data, const char* text, int first, int length) {
        CHECK(data == address(fake.data) && first == 0 && length == 8);
        const int size = static_cast<int>(std::strlen(text));
        const int padding = (length - size) / 2;
        std::memset(fake.data.data() + 0x80, ' ', 8);
        std::memcpy(fake.data.data() + 0x80 + padding, text, size);
        ++fake.writes;
        return padding + size;
    },
    [](std::uintptr_t owner, std::uintptr_t data) {
        CHECK(owner == 0xABC1);
        fake.shown.assign(reinterpret_cast<const char*>(data + 0x80), 8);
    },
    [](std::uintptr_t data) -> const char* {
        std::memcpy(fake.decoded.data(), reinterpret_cast<const char*>(data + 0x80), 8);
        return fake.decoded.data();
    },
    [](std::uint32_t id) -> std::uintptr_t { return id == 7 ? address(fake.parts) : 0; }
};

static void test_text()
{
    CHECK(clean_plate("  leonida ").view() == "LEONIDA" && clean_plate("vice-6!").view() == "VICE6");
    CHECK(clean_plate("A B 123456").view() == "A B 1234" && clean_plate("ABCDEFG HI").view() == "ABCDEFG");
    CHECK(clean_plate(" -' ").empty() && clean_plate("abc") == clean_plate("ABC"));
}

static void test_setting(vise::Host host)
{
    world = {};
    reset_fake("OLD 123");
    Plates plates(functions);
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::plate_saved && !fake.writes);
    world.in_vehicle = true;
    CHECK(plates.read(host, world.vehicle).view() == "OLD 123");
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::plate_set);
    CHECK(fake.shown == " VICE6  " && plates.read(host, world.vehicle).view() == "VICE6");
    CHECK(std::memcmp(fake.parts.data() + 0x508, " VICE6  ", 8) == 0 && fake.parts[0x510] == 1);
    world.plate_type = 3;
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::no_plate && fake.writes == 1);
    world.plate_type = 2;
    put(fake.data, 0x88, std::uintptr_t{0});
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::plate_refused && fake.writes == 1);
    fake.broken = true;
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::plate_refused);
    fake.broken = false;
    CHECK(set_plate(host, plates, clean_plate("VICE6")) == ToolResult::plates_off);
}

static void test_spawned(vise::Host host)
{
    const auto wanted = clean_plate("LEONIDA");
    const auto watch = [&](PlateFitter& fitter, Plates& plates, std::uint64_t from, std::uint64_t to) {
        for (auto now = from; now <= to; now += 50) {
            if (const auto result = fitter.update(host, plates, now); result != ToolResult::none)
                return result;
        }
        return ToolResult::none;
    };
    world = {};
    reset_fake("OLD 123");
    Plates plates(functions);
    PlateFitter fitter;
    fitter.begin(world.vehicle, {}, 0);
    CHECK(!fitter.active());

    fake.loaded = false;
    fitter.begin(world.vehicle, wanted, 0);
    CHECK(watch(fitter, plates, 0, 400) == ToolResult::none && !fake.writes);
    fake.loaded = true;
    CHECK(watch(fitter, plates, 450, 800) == ToolResult::none && fake.writes == 1 && fake.shown == "LEONIDA ");
    std::memcpy(fake.data.data() + 0x80, "GAME 999", 8);
    CHECK(watch(fitter, plates, 850, 2500) == ToolResult::none && !fitter.active());
    CHECK(fake.writes == 3 && plates.read(host, world.vehicle) == wanted);

    fake.loaded = false;
    fitter.begin(world.vehicle, wanted, 0);
    CHECK(watch(fitter, plates, 0, 2500) == ToolResult::plate_missed && !fitter.active());
    world.plate_type = 3;
    fitter.begin(world.vehicle, wanted, 0);
    CHECK(watch(fitter, plates, 0, 2500) == ToolResult::none && !fitter.active());
    world.plate_type = 0;
    world.exists = false;
    fitter.begin(world.vehicle, wanted, 0);
    CHECK(watch(fitter, plates, 0, 0) == ToolResult::none && !fitter.active());
}

static void test_build(vise_host_api_v1 api)
{
    static std::array<std::uint8_t, 32> code{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17};
    const memory::Opening openings[] = {{0, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16}},
                                        {1, {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17}}};
    CHECK(!memory::first_difference(address(code), openings));
    code[16] = 0;
    CHECK(memory::first_difference(address(code), openings) == &openings[1]);
    CHECK(memory::first_difference(0, openings) == &openings[0]);

    static std::uint32_t timestamp = 0x6AF783D4;
    static std::uint64_t image_size = 184995840;
    api.target_image = [](void*, vise_target_image_info_v1* target) {
        target->build = vise::view("1.0.2.1");
        target->image_size = image_size;
        target->coff_timestamp = timestamp;
        target->base_address = 0;
        return VISE_OK;
    };
    CHECK(memory::known_image(vise::Host(&api)));
    image_size = 185020416;
    CHECK(memory::known_image(vise::Host(&api)));
    image_size = 184995839;
    CHECK(!memory::known_image(vise::Host(&api)));
    image_size = 184995840;
    timestamp = 1;
    CHECK(!memory::known_image(vise::Host(&api)));
    Plates plates;
    world = {};
    CHECK(set_plate(vise::Host(&api), plates, clean_plate("VICE6")) == ToolResult::needs_known_build);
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
    test_text();
    test_setting(host);
    test_spawned(host);
    test_build(api);
    std::puts("plate tests passed");
}
