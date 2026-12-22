#pragma once

#include "accounts.hpp"
#include "gameplay/result.hpp"

#include <vise.hpp>

namespace veyron {

class Money {
public:
    std::int64_t balance(vise::Host host, money::Account account) noexcept;
    ToolResult change(vise::Host host, money::Account account, std::int64_t dollars) noexcept;
    std::int64_t total() const noexcept { return latest; }

private:
    bool resolve(vise::Host host) noexcept;
    ToolResult deposit(vise::Host host, money::Account account, std::int64_t held, std::int64_t dollars) noexcept;
    ToolResult withdraw(vise::Host host, money::Account account, std::int64_t held, std::int64_t dollars) noexcept;

    std::uint64_t add_cash = 0;
    std::uint64_t bank_credit = 0;
    std::uint64_t bank_debit = 0;
    std::int64_t latest = money::unknown;
};

}
