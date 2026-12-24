#include "input/gamepad.hpp"
#include "dualsense_reader.hpp"
#include "platform/platform.hpp"

#include <windows.h>
#include <Xinput.h>

#include <bit>
#include <cstdlib>
#include <string_view>

namespace veyron {
namespace {

DualSenseReader dualsense;

void apply_dpad(Gamepad& pad, bool up, bool down, bool left, bool right) noexcept
{
    if (up || down || left || right) {
        pad.x = (right - left) * 32767;
        pad.y = (down - up) * 32767;
    }
}

bool steers(int stick_x, int stick_y, int left_trigger, int right_trigger, int trigger_limit) noexcept
{
    constexpr int stick_limit = 16000;
    return std::abs(stick_x) > stick_limit || std::abs(stick_y) > stick_limit ||
           left_trigger > trigger_limit || right_trigger > trigger_limit;
}

struct SDL_Gamepad;
enum Button {
    south = 0, east = 1, west = 2, left_stick = 7, left_shoulder = 9, right_shoulder = 10,
    dpad_up = 11, dpad_down, dpad_left, dpad_right
};
enum Axis { left_x = 0, left_y, right_x, right_y, left_trigger, right_trigger };
enum Label { label_b = 2, label_cross = 5 };

struct SdlApi {
    HMODULE module;

    template<class T>
    T resolve(const char* name) const noexcept
    {
        return std::bit_cast<T>(GetProcAddress(module, name));
    }

    void (*lock)() = resolve<decltype(lock)>("SDL_LockJoysticks");
    void (*unlock)() = resolve<decltype(unlock)>("SDL_UnlockJoysticks");
    std::uint32_t* (*list)(int*) = resolve<decltype(list)>("SDL_GetGamepads");
    void (*release)(void*) = resolve<decltype(release)>("SDL_free");
    SDL_Gamepad* (*find)(std::uint32_t) = resolve<decltype(find)>("SDL_GetGamepadFromID");
    const char* (*name)(std::uint32_t) = resolve<decltype(name)>("SDL_GetJoystickNameForID");
    bool (*button)(SDL_Gamepad*, int) = resolve<decltype(button)>("SDL_GetGamepadButton");
    std::int16_t (*axis)(SDL_Gamepad*, int) = resolve<decltype(axis)>("SDL_GetGamepadAxis");
    int (*label)(SDL_Gamepad*, int) = resolve<decltype(label)>("SDL_GetGamepadButtonLabel");

    std::uint32_t active = 0;
    std::uint64_t retry_at = 0;

    Gamepad read(std::uint64_t now) noexcept
    {
        if (now < retry_at || !lock || !unlock || !list || !release || !find || !name || !button)
            return {};

        Gamepad pad;
        lock();
        auto* device = active ? find(active) : nullptr;
        if (!device) {
            active = 0;
            int count = 0;
            auto* ids = list(&count);
            for (int i = 0; ids && i < count; ++i) {
                const auto* device_name = name(ids[i]);
                if (device_name && std::string_view(device_name) == "VISE Virtual Controller")
                    continue;
                device = find(ids[i]);
                if (device) {
                    active = ids[i];
                    break;
                }
            }
            release(ids);
        }
        if (device) {
            pad.id = active;
            pad.select = button(device, south);
            pad.back = button(device, east);
            pad.pin = button(device, west);
            apply_dpad(pad, button(device, dpad_up), button(device, dpad_down),
                       button(device, dpad_left), button(device, dpad_right));
            if (axis) {
                pad.steering = steers(axis(device, left_x), axis(device, left_y), axis(device, left_trigger),
                                      axis(device, right_trigger), 10000);
                const auto pushed = [&](Axis which) { return static_cast<float>(axis(device, which)) / 32767.f; };
                pad.sticks = {pushed(left_x), -pushed(left_y), pushed(right_x), -pushed(right_y),
                              pushed(left_trigger), pushed(right_trigger),
                              button(device, left_stick), button(device, left_shoulder),
                              button(device, right_shoulder)};
            }
            if (label) {
                switch (label(device, south)) {
                case label_cross: pad.prompts = Prompts::playstation; break;
                case label_b: pad.prompts = Prompts::nintendo; break;
                }
            }
        } else {
            retry_at = now + 500;
        }
        unlock();
        return pad;
    }
};

Gamepad read_xinput() noexcept
{
    static std::uint64_t retry_at[XUSER_MAX_COUNT]{};
    const auto now = now_ms();
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        if (now < retry_at[i])
            continue;
        XINPUT_STATE state{};
        if (XInputGetState(i, &state) != ERROR_SUCCESS) {
            retry_at[i] = now + 750;
            continue;
        }
        const auto& input = state.Gamepad;
        Gamepad pad;
        pad.id = (1ULL << 32) + i;
        pad.select = (input.wButtons & XINPUT_GAMEPAD_A) != 0;
        pad.back = (input.wButtons & XINPUT_GAMEPAD_B) != 0;
        pad.pin = (input.wButtons & XINPUT_GAMEPAD_X) != 0;
        pad.steering = steers(input.sThumbLX, input.sThumbLY, input.bLeftTrigger, input.bRightTrigger, 80);
        const auto pushed = [](SHORT stick) { return static_cast<float>(stick) / 32767.f; };
        pad.sticks = {pushed(input.sThumbLX), pushed(input.sThumbLY), pushed(input.sThumbRX), pushed(input.sThumbRY),
                      static_cast<float>(input.bLeftTrigger) / 255.f, static_cast<float>(input.bRightTrigger) / 255.f,
                      (input.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) != 0,
                      (input.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0,
                      (input.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0};
        apply_dpad(pad, input.wButtons & XINPUT_GAMEPAD_DPAD_UP, input.wButtons & XINPUT_GAMEPAD_DPAD_DOWN,
                   input.wButtons & XINPUT_GAMEPAD_DPAD_LEFT, input.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT);
        return pad;
    }
    return {};
}

}

Gamepad read_gamepad() noexcept
{
    const auto now = now_ms();
    if (auto pad = dualsense.poll(now); pad.id)
        return pad;
    if (auto module = GetModuleHandleW(L"SDL3.dll")) {
        static SdlApi sdl{module};
        if (sdl.module != module)
            sdl = SdlApi{module};
        if (auto pad = sdl.read(now); pad.id)
            return pad;
    }
    return read_xinput();
}

void release_gamepad() noexcept
{
    dualsense.close();
}

}
