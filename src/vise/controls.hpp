#pragma once

#include <vise_game.hpp>
#include <vise_natives.hpp>
#include <compat/vicehook/main.h>

#include <array>

namespace veyron {

struct MenuButtons {
    decltype(&blockGameInput) block_input = nullptr;
    decltype(&blockGameKey) block_key = nullptr;

    void capture() const noexcept
    {
        if (block_input)
            block_input(VH_BLOCK_PAD_NAV);
        if (block_key) {
            for (const int key : {VK_F3, VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_BACK})
                block_key(key);
        }
    }
};

MenuButtons menu_buttons() noexcept;

inline vise_status_t suppress_menu_actions(vise::Host host) noexcept
{
    static constexpr auto actions = [] {
        constexpr std::string_view names[] = {
            "INPUT_PHONE", "INPUT_HUD_SPECIAL", "INPUT_VEH_RADIO_WHEEL", "INPUT_RADIO_WHEEL",
            "INPUT_DETONATE", "INPUT_SCOPED_DETONATE", "INPUT_CONTEXT",
            "INPUT_JUMP", "INPUT_DUCK", "INPUT_VEH_HANDBRAKE", "INPUT_VEH_CIN_CAM",
            "INPUT_GAME_MENU_UP", "INPUT_GAME_MENU_DOWN", "INPUT_GAME_MENU_LEFT", "INPUT_GAME_MENU_RIGHT",
            "INPUT_GAME_MENU_ACCEPT", "INPUT_GAME_MENU_CANCEL", "INPUT_FRONTEND_ACCEPT", "INPUT_FRONTEND_CANCEL",
            "INPUT_FRONTEND_UP", "INPUT_FRONTEND_DOWN", "INPUT_FRONTEND_LEFT", "INPUT_FRONTEND_RIGHT",
            "INPUT_CELLPHONE_UP", "INPUT_CELLPHONE_DOWN", "INPUT_CELLPHONE_LEFT", "INPUT_CELLPHONE_RIGHT",
            "INPUT_CELLPHONE_CANCEL", "INPUT_CELLPHONE_SELECT"
        };
        std::array<std::uint32_t, std::size(names)> hashes{};
        for (std::size_t i = 0; i < hashes.size(); ++i)
            hashes[i] = vise::game::joaat32(names[i]);
        return hashes;
    }();

    for (const int group : {0, 2}) {
        for (const auto action : actions) {
            vise::NativeCall call;
            call.push_i32(group);
            call.push_u32(action);
            call.push_bool(true);
            const auto result = host.invoke_native(vise::natives::PAD::DISABLE_CONTROL_ACTION, &call.ctx);
            if (result != VISE_OK)
                return result;
        }
    }
    return VISE_OK;
}

}
