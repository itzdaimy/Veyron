#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace veyron {

inline constexpr std::size_t longest_name = 24;
inline constexpr std::size_t largest_named_file = 16 * 1024;

std::string clean_name(std::string_view text);
bool same_name(std::string_view a, std::string_view b) noexcept;
bool sorts_before(std::string_view a, std::string_view b) noexcept;
std::string numbered(std::string_view name, int number);
std::string plain_text(const std::wstring& text);
std::string json_file_name(std::string_view name, std::string_view prefix);

std::vector<std::filesystem::path> json_files(const std::filesystem::path& folder);
std::optional<std::string> read_named_file(const std::filesystem::path& path);
bool make_folder(const std::filesystem::path& folder);

}
