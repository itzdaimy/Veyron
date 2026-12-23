#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace veyron {

struct PlateText {
    static constexpr std::size_t longest = 8;

    std::array<char, longest + 1> letters{};
    std::uint8_t length = 0;

    std::string_view view() const noexcept { return {letters.data(), length}; }
    bool empty() const noexcept { return length == 0; }
    bool operator==(const PlateText&) const = default;
};

constexpr char plate_letter(char letter) noexcept
{
    if (letter >= 'a' && letter <= 'z')
        return static_cast<char>(letter - 'a' + 'A');
    const bool allowed = (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == ' ';
    return allowed ? letter : '\0';
}

constexpr PlateText clean_plate(std::string_view raw) noexcept
{
    PlateText plate;
    for (const char typed : raw) {
        const char letter = plate_letter(typed);
        if (letter && plate.length < PlateText::longest && (letter != ' ' || plate.length))
            plate.letters[plate.length++] = letter;
    }
    while (plate.length && plate.letters[plate.length - 1] == ' ')
        plate.letters[--plate.length] = '\0';
    return plate;
}

}
