#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace veyron {
std::filesystem::path settings_path();
bool focused() noexcept;
bool key_held(int key) noexcept;
std::uint64_t now_ms() noexcept;
bool uses_miles() noexcept;
std::optional<std::string> clipboard_text();
bool copy_text(std::string_view text);
bool open_folder(const std::filesystem::path& folder);
bool show_file(const std::filesystem::path& file);
}
