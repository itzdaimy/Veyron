#pragma once

#include "recruiter.hpp"

#include <array>
#include <optional>

namespace veyron {

class Squad {
public:
    static constexpr std::uint64_t check_interval = 500;
    static constexpr std::uint64_t seat_patience = 6000;
    static constexpr float too_far = 60.f;

    ToolResult hire(vise::Host host, const GuardOptions& options, std::uint64_t now) noexcept;
    ToolResult update(vise::Host host, const GuardOptions& options, bool settled, std::uint64_t now) noexcept;
    ToolResult bring(vise::Host host) noexcept;
    ToolResult heal(vise::Host host) noexcept;
    ToolResult dismiss(vise::Host host) noexcept;

    int size() const noexcept { return count; }
    bool hiring() const noexcept { return recruiter.busy(); }
    unsigned progress() const noexcept { return recruiter.progress(); }

private:
    struct Guard {
        vise::NativeHandle ped{};
        GuardWeapon weapon = GuardWeapon::own;
        std::uint8_t tries = 0;
        bool armed = false;
        bool protected_now = false;
        std::uint64_t next_try = 0;
        std::uint64_t apart_since = 0;
        std::uint64_t fought_at = 0;
    };

    struct Area {
        vise::Vec3 center;
        float heading;
        float distance;
        vise::NativeHandle car;
    };

    std::optional<Area> area(vise::game::NativeInvoker game, vise::NativeHandle ped) const noexcept;
    int free_place(vise::game::NativeInvoker game, const Area& around) const noexcept;
    ToolResult recruit(vise::Host host, std::uint64_t now) noexcept;
    ToolResult look_after(vise::Host host, const GuardOptions& options, bool settled, std::uint64_t now) noexcept;
    ToolResult arm(vise::Host host, Guard& guard, GuardWeapon weapon, std::uint64_t now) noexcept;
    void keep_close(vise::game::NativeInvoker game, Guard& guard, const Area& around, int& seat,
                    std::uint64_t now) noexcept;
    void drop(vise::game::NativeInvoker game, int index) noexcept;
    void release(vise::Host host) noexcept;

    std::array<Guard, most_guards> guards{};
    int count = 0;
    vise::NativeHandle leader{};
    Recruiter recruiter;
    std::uint64_t give_native = 0;
    std::uint64_t next_check = 0;
};

}
