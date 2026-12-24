#pragma once

#include <vise.hpp>

#include <cstdint>
#include <optional>

namespace veyron {

class SpeedReader {
public:
    std::optional<float> read(vise::Host host, std::uint64_t now) noexcept;
    void reset() noexcept { *this = {}; }

private:
    vise::NativeHandle car{};
    float shown = 0;
    std::uint64_t last = 0;
    int game_time = 0;
    std::uint64_t moved_at = 0;
};

}
