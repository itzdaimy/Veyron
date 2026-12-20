#pragma once

#include <cstdint>

namespace veyron {

struct Preferences {
    std::uint8_t scale = 100;
    std::uint8_t opacity = 95;

    bool operator==(const Preferences&) const = default;
};

Preferences load_preferences() noexcept;
bool save_preferences(Preferences preferences) noexcept;

}
