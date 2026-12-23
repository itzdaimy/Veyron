#pragma once

#include "nitrous.hpp"
#include "options.hpp"
#include "gameplay/toggle.hpp"

#include <vise_game.hpp>

#include <cstdint>

namespace veyron {

class Tuning {
public:
    void update(vise::Host host, const TuningOptions& options, ToggleSet toggles, std::uint64_t now) noexcept;

private:
    struct Setup {
        TuningOptions options;
        ToggleSet extras = 0;

        bool operator==(const Setup&) const = default;
        bool has(Toggle extra) const noexcept { return (extras & bit(extra)) != 0; }
    };

    void move_to(vise::game::NativeInvoker game, vise::NativeHandle target) noexcept;
    void apply_extras(vise::game::NativeInvoker game, const Setup& wanted, std::uint64_t now) noexcept;
    void remove_extras(vise::game::NativeInvoker game, ToggleSet extras) noexcept;

    Setup requested;
    Setup applied;
    Nitrous nitrous;
    vise::NativeHandle car{};
    std::uint64_t next = 0;
    std::uint64_t fuel_at = 0;
};

}
