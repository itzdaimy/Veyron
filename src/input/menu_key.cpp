#include "menu_key.hpp"

#include <windows.h>

#include <algorithm>

namespace veyron {

static_assert(default_menu_key == VK_F3);

struct NamedKey {
    std::string_view name;
    std::uint8_t key;
};

static constexpr NamedKey menu_keys[] = {
    {"F1", VK_F1}, {"F2", VK_F2}, {"F3", VK_F3}, {"F4", VK_F4}, {"F5", VK_F5}, {"F6", VK_F6},
    {"F7", VK_F7}, {"F8", VK_F8}, {"F9", VK_F9}, {"F10", VK_F10}, {"F11", VK_F11}, {"F12", VK_F12},
    {"Insert", VK_INSERT}, {"Delete", VK_DELETE}, {"Home", VK_HOME}, {"End", VK_END},
    {"PageUp", VK_PRIOR}, {"PageDown", VK_NEXT}
};

static char lower(char letter) noexcept
{
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

std::optional<std::uint8_t> find_menu_key(std::string_view name) noexcept
{
    for (const auto& [known, key] : menu_keys) {
        if (std::equal(name.begin(), name.end(), known.begin(), known.end(),
                       [](char a, char b) { return lower(a) == lower(b); }))
            return key;
    }
    return std::nullopt;
}

std::string_view menu_key_name(std::uint8_t key) noexcept
{
    for (const auto& [name, known] : menu_keys) {
        if (known == key)
            return name;
    }
    return "F3";
}

}
