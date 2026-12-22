#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <string_view>

namespace veyron::money {

enum class Account : std::uint8_t { wallet, bank, stash };

struct AccountInfo {
    std::string_view name;
    std::uint32_t hash;
    std::int64_t limit;
};

inline constexpr std::array<AccountInfo, 3> accounts = {{
    {"Wallet", 0x96F2DE61, 1'000'000},
    {"Bank", 0x545AA73A, 999'999'999},
    {"Stash", 0xA1768710, 999'999'999}
}};

inline constexpr std::array<std::int64_t, 7> amounts = {1'000, 5'000, 10'000, 50'000, 100'000, 500'000, 1'000'000};

inline constexpr std::int64_t unknown = -1;

constexpr const AccountInfo& info(Account account) noexcept
{
    return accounts[static_cast<std::size_t>(account)];
}

inline std::array<char, 16> format(std::int64_t dollars) noexcept
{
    std::array<char, 16> text{};
    const int millions = static_cast<int>(dollars / 1'000'000 % 1'000);
    const int thousands = static_cast<int>(dollars / 1'000 % 1'000);
    const int rest = static_cast<int>(dollars % 1'000);
    if (millions)
        std::snprintf(text.data(), text.size(), "$%d,%03d,%03d", millions, thousands, rest);
    else if (thousands)
        std::snprintf(text.data(), text.size(), "$%d,%03d", thousands, rest);
    else
        std::snprintf(text.data(), text.size(), "$%d", rest);
    return text;
}

}
