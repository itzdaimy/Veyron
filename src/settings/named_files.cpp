#include "named_files.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <system_error>

namespace veyron {

namespace fs = std::filesystem;

static constexpr std::size_t most_files_checked = 200;

static char lower(char letter) noexcept
{
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

static bool allowed(char letter) noexcept
{
    return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') ||
           letter == ' ' || letter == '-' || letter == '\'';
}

std::string clean_name(std::string_view text)
{
    std::string name;
    for (const char letter : text) {
        if (name.size() == longest_name)
            break;
        const bool repeated_space = letter == ' ' && (name.empty() || name.back() == ' ');
        if (allowed(letter) && !repeated_space)
            name += letter;
    }
    while (!name.empty() && name.back() == ' ')
        name.pop_back();
    return name;
}

bool same_name(std::string_view a, std::string_view b) noexcept
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) { return lower(x) == lower(y); });
}

bool sorts_before(std::string_view a, std::string_view b) noexcept
{
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                        [](char x, char y) { return lower(x) < lower(y); });
}

std::string numbered(std::string_view name, int number)
{
    const auto suffix = ' ' + std::to_string(number);
    return clean_name(name.substr(0, longest_name - suffix.size())) + suffix;
}

std::string plain_text(const std::wstring& text)
{
    std::string plain;
    for (const wchar_t letter : text)
        plain += letter >= L' ' && letter <= L'~' ? static_cast<char>(letter) : '?';
    return plain;
}

static bool reserved_by_windows(std::string_view name) noexcept
{
    for (const std::string_view device : {"con", "prn", "aux", "nul"}) {
        if (same_name(name, device))
            return true;
    }
    return name.size() == 4 && (same_name(name.substr(0, 3), "com") || same_name(name.substr(0, 3), "lpt")) &&
           name[3] >= '0' && name[3] <= '9';
}

std::string json_file_name(std::string_view name, std::string_view prefix)
{
    return (reserved_by_windows(name) ? std::string(prefix) + ' ' : std::string{}) + std::string(name) + ".json";
}

std::vector<fs::path> json_files(const fs::path& folder)
{
    std::vector<fs::path> files;
    std::error_code error;
    for (fs::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error)) {
        std::error_code unreadable;
        if (entry->path().extension() == L".json" && entry->is_regular_file(unreadable))
            files.push_back(entry->path());
        if (files.size() == most_files_checked)
            break;
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::optional<std::string> read_named_file(const fs::path& path)
{
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error || size > largest_named_file)
        return std::nullopt;
    std::ifstream file(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(file), {}};
    if (file.bad())
        return std::nullopt;
    return text;
}

bool make_folder(const fs::path& folder)
{
    std::error_code error;
    fs::create_directories(folder, error);
    return !folder.empty() && fs::is_directory(folder, error);
}

}
