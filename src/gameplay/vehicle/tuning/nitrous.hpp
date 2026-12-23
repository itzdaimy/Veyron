#pragma once

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Nitrous {
public:
    void fill(vise::game::NativeInvoker game, vise::NativeHandle car, std::uint64_t now) noexcept;
    void take_back(vise::game::NativeInvoker game, vise::NativeHandle car) noexcept;

private:
    bool fitted = false;
    bool own_tank = false;
    std::uint64_t fitted_at = 0;
};

}
