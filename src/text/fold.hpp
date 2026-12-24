#pragma once

#include <string_view>

namespace veyron::text {

template <typename Add>
void fold(std::string_view text, Add&& add) noexcept
{
    constexpr std::string_view accents = "aaaaaaaceeeeiiiidnoooooxouuuuyps";
    static_assert(accents.size() == 32);
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto letter = static_cast<unsigned char>(text[i]);
        if (letter >= 'A' && letter <= 'Z') {
            add(static_cast<char>(letter - 'A' + 'a'));
        } else if (letter == 0xC3 && i + 1 < text.size()) {
            add(accents[static_cast<unsigned char>(text[++i]) & 0x1F]);
        } else if (letter < 0x80 && letter != '\'') {
            add(static_cast<char>(letter));
        }
    }
}

}
