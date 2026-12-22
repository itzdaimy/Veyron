#include "money.hpp"
#include "gameplay/player/player.hpp"

#include <algorithm>

namespace veyron {

using money::Account;

static bool find(vise::Host host, std::string_view name, std::uint64_t& hash) noexcept
{
    if (!hash) {
        std::uint64_t found = 0;
        if (host.resolve_native_name(name, &found) == VISE_OK)
            hash = found;
    }
    return hash != 0;
}

static std::int64_t invoke(vise::Host host, std::uint64_t hash, vise::NativeCall& call) noexcept
{
    if (host.invoke_native(hash, call) != VISE_OK || !call.ctx.return_count)
        return money::unknown;
    return std::max(call.return_i64(), money::unknown);
}

static std::int64_t book(vise::Host host, std::uint64_t add_cash, Account account, std::int64_t dollars) noexcept
{
    vise::NativeCall call;
    call.push_u32(money::info(account).hash);
    call.push_i64(dollars);
    return invoke(host, add_cash, call);
}

static std::int64_t transfer(vise::Host host, std::uint64_t transaction, std::int64_t dollars) noexcept
{
    vise::NativeCall call;
    call.push_i64(dollars);
    return invoke(host, transaction, call);
}

bool Money::resolve(vise::Host host) noexcept
{
    const bool cash = find(host, "VISE::_ADD_CASH", add_cash);
    const bool credit = find(host, "VISE::_BANK_CREDIT", bank_credit);
    return find(host, "VISE::_BANK_DEBIT", bank_debit) && cash && credit;
}

std::int64_t Money::balance(vise::Host host, Account account) noexcept
{
    return resolve(host) ? book(host, add_cash, account, 0) : money::unknown;
}

ToolResult Money::change(vise::Host host, Account account, std::int64_t dollars) noexcept
{
    vise::NativeHandle ped;
    if (const auto result = check_player(host, ped); result != ToolResult::none)
        return result;
    if (!resolve(host))
        return ToolResult::money_unavailable;
    const auto held = balance(host, account);
    if (held == money::unknown)
        return ToolResult::unavailable;
    return dollars > 0 ? deposit(host, account, held, dollars) : withdraw(host, account, held, -dollars);
}

ToolResult Money::deposit(vise::Host host, Account account, std::int64_t held, std::int64_t dollars) noexcept
{
    const auto room = money::info(account).limit - held;
    if (room <= 0)
        return ToolResult::money_full;
    const auto added = std::min(dollars, room);
    if (account == Account::bank) {
        const auto booked = transfer(host, bank_credit, added);
        if (booked <= 0)
            return booked ? ToolResult::money_busy : ToolResult::money_full;
        latest = held + booked;
        return ToolResult::money_changed;
    }
    const auto total = book(host, add_cash, account, added);
    if (total == money::unknown)
        return ToolResult::unavailable;
    latest = total;
    return ToolResult::money_changed;
}

ToolResult Money::withdraw(vise::Host host, Account account, std::int64_t held, std::int64_t dollars) noexcept
{
    if (!held)
        return ToolResult::money_empty;
    const auto taken = std::min(dollars, held);
    if (account == Account::bank) {
        if (transfer(host, bank_debit, taken) <= 0)
            return ToolResult::money_busy;
        latest = held - taken;
        return ToolResult::money_changed;
    }
    const auto total = book(host, add_cash, account, -taken);
    if (total == money::unknown)
        return ToolResult::unavailable;
    latest = total;
    return ToolResult::money_changed;
}

}
