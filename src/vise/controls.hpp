#pragma once

#include <vise_game.hpp>
#include <vise_natives.hpp>

#include <array>

namespace veyron {

inline constexpr auto actions = [] {
    constexpr std::string_view names[] = {
        "INPUT_MOVE_LR", "INPUT_MOVE_UD", "INPUT_MOVE_UP_ONLY", "INPUT_MOVE_DOWN_ONLY",
        "INPUT_MOVE_LEFT_ONLY", "INPUT_MOVE_RIGHT_ONLY", "INPUT_SPRINT", "INPUT_JUMP",
        "INPUT_DUCK", "INPUT_COVER", "INPUT_ENTER", "INPUT_CONTEXT", "INPUT_CONTEXT_Y",
        "INPUT_LOOK_LR", "INPUT_LOOK_UD", "INPUT_LOOK_UP_ONLY", "INPUT_LOOK_DOWN_ONLY",
        "INPUT_LOOK_LEFT_ONLY", "INPUT_LOOK_RIGHT_ONLY", "INPUT_LOOK_BEHIND", "INPUT_NEXT_CAMERA",
        "INPUT_ATTACK", "INPUT_ATTACK2", "INPUT_AIM", "INPUT_RELOAD", "INPUT_MELEE_ATTACK_LIGHT",
        "INPUT_MELEE_ATTACK_HEAVY", "INPUT_MELEE_BLOCK", "INPUT_OPEN_WHEEL_MENU",
        "INPUT_SELECT_WEAPON", "INPUT_PHONE", "INPUT_SPECIAL_ABILITY", "INPUT_HUD_SPECIAL",
        "INPUT_VEH_MOVE_LR", "INPUT_VEH_MOVE_UD", "INPUT_VEH_MOVE_LEFT_ONLY", "INPUT_VEH_MOVE_RIGHT_ONLY",
        "INPUT_VEH_ACCELERATE", "INPUT_VEH_BRAKE", "INPUT_VEH_HANDBRAKE", "INPUT_VEH_EXIT",
        "INPUT_VEH_HORN", "INPUT_VEH_ATTACK", "INPUT_VEH_ATTACK2", "INPUT_VEH_AIM",
        "INPUT_VEH_LOOK_BEHIND", "INPUT_VEH_DUCK", "INPUT_VEH_HEADLIGHT", "INPUT_VEH_RADIO_WHEEL",
        "INPUT_GAME_MENU_UP", "INPUT_GAME_MENU_DOWN", "INPUT_GAME_MENU_LEFT", "INPUT_GAME_MENU_RIGHT",
        "INPUT_GAME_MENU_ACCEPT", "INPUT_GAME_MENU_CANCEL", "INPUT_FRONTEND_ACCEPT", "INPUT_FRONTEND_CANCEL",
        "INPUT_FRONTEND_UP", "INPUT_FRONTEND_DOWN", "INPUT_FRONTEND_LEFT", "INPUT_FRONTEND_RIGHT",
        "INPUT_CELLPHONE_CANCEL", "INPUT_CELLPHONE_SELECT", "INPUT_VEH_CIN_CAM", "INPUT_VEH_DUCK_OVERRIDE"
    };
    std::array<std::uint32_t, std::size(names)> hashes{};
    for (std::size_t i = 0; i < hashes.size(); ++i)
        hashes[i] = vise::game::joaat32(names[i]);
    return hashes;
}();

inline vise_status_t suppress_controls(vise::Host host) noexcept
{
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
