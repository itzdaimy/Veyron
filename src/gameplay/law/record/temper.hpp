#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

enum class Temper : std::uint8_t { professional, hardened, violent, psycho, unknown };

inline constexpr std::array<std::string_view, 4> temper_names{"Professional", "Hardened", "Violent", "Psycho"};

}
