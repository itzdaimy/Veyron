#pragma once

#include "settings/setup.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace veyron {

inline constexpr std::size_t longest_profile_name = 24;
inline constexpr std::size_t largest_profile = 16 * 1024;

struct Profile {
    std::array<char, longest_profile_name + 1> label{};
    Setup setup;

    std::string_view name() const noexcept { return label.data(); }
    void rename(std::string_view name) noexcept;
};

struct ProfileList {
    static constexpr std::size_t capacity = 20;

    std::array<Profile, capacity> profiles{};
    std::uint8_t count = 0;

    const Profile* at(int index) const noexcept
    {
        return index >= 0 && index < count ? &profiles[static_cast<std::size_t>(index)] : nullptr;
    }
};

inline void Profile::rename(std::string_view name) noexcept
{
    label = {};
    name.copy(label.data(), longest_profile_name);
}

std::string clean_name(std::string_view text);
std::optional<Profile> read_profile(std::string_view text);
std::string write_profile(const Profile& profile);

}
