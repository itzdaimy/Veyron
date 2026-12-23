#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>

namespace veyron {

enum class Existing : std::uint8_t { keep, replace };

bool write_file(const std::filesystem::path& path, std::string_view text, Existing existing) noexcept;

}
