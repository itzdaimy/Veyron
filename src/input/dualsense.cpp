#include "dualsense.hpp"

#include <cstdlib>

namespace veyron {

Gamepad decode_dualsense(std::span<const std::uint8_t> report) noexcept
{
    if (report.empty())
        return {};

    std::size_t buttons = 0;
    std::size_t stick = 1;
    std::size_t triggers = 5;
    if (report[0] == 0x31 && report.size() == 78) {
        buttons = 9;
        stick = 2;
        triggers = 6;
    } else if (report[0] == 0x01 && report.size() == 64) {
        buttons = 8;
    } else if (report[0] == 0x01 && (report.size() == 10 || report.size() == 78)) {
        buttons = 5;
        triggers = 8;
    } else {
        return {};
    }

    const auto face = report[buttons];
    Gamepad pad{dualsense_id, Prompts::playstation};
    pad.select = (face & 0x20) != 0;
    pad.back = (face & 0x40) != 0;
    pad.pin = (face & 0x10) != 0;
    const auto tilted = [&](std::size_t axis) { return std::abs(report[axis] - 128) > 64; };
    const auto pressed = [&](std::size_t trigger) { return report[trigger] > 80; };
    pad.steering = tilted(stick) || tilted(stick + 1) || pressed(triggers) || pressed(triggers + 1);
    const auto across = [&](std::size_t axis) { return static_cast<float>(report[axis] - 128) / 128.f; };
    const auto pull = [&](std::size_t trigger) { return static_cast<float>(report[trigger]) / 255.f; };
    const auto shoulders = report[buttons + 1];
    pad.sticks = {across(stick), -across(stick + 1), across(stick + 2), -across(stick + 3),
                  pull(triggers), pull(triggers + 1),
                  (shoulders & 0x40) != 0, (shoulders & 0x01) != 0, (shoulders & 0x02) != 0};
    const int hat = face & 0x0F;
    if (hat < 8) {
        constexpr int horizontal[] = {0, 1, 1, 1, 0, -1, -1, -1};
        constexpr int vertical[] = {-1, -1, 0, 1, 1, 1, 0, -1};
        pad.x = horizontal[hat] * 32767;
        pad.y = vertical[hat] * 32767;
    }
    return pad;
}

}
