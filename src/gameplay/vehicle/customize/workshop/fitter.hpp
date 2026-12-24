#pragma once

#include "part_set.hpp"
#include "game/parts/parts.hpp"

namespace veyron {

void swap_part(vise::Host host, vise::NativeHandle car, std::uint32_t current, std::uint32_t wanted) noexcept;

class Fitter {
public:
    static constexpr std::size_t parts_per_tick = 8;
    static constexpr std::uint64_t settle_time = 400;
    static constexpr int most_attempts = 2;

    void begin(vise::NativeHandle target, const PartSet& parts) noexcept;
    bool update(vise::Host host, CarParts& parts, Originals* originals, std::uint64_t now) noexcept;

    bool busy() const noexcept { return attempt > 0; }
    vise::NativeHandle vehicle() const noexcept { return car; }
    int wanted() const noexcept;
    int taken() const noexcept;
    bool all_taken() const noexcept;
    unsigned progress() const noexcept;

private:
    struct Job {
        FittedPart goal;
        std::uint32_t before = 0;
        bool known = false;
        bool done = false;
    };

    void fit(vise::Host host, CarParts& parts, Originals* originals, Job& job) noexcept;
    void check(vise::Host host, CarParts& parts) noexcept;

    std::array<Job, PartSet::capacity> jobs{};
    std::size_t count = 0;
    std::size_t next = 0;
    int attempt = 0;
    vise::NativeHandle car{};
    std::uint64_t check_at = 0;
};

}
