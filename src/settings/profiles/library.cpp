#include "library.hpp"
#include "settings/file.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <system_error>
#include <utility>

namespace veyron {

namespace fs = std::filesystem;

static constexpr std::size_t most_files_checked = 200;

static char lower(char letter) noexcept
{
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

static bool same_name(std::string_view a, std::string_view b) noexcept
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](char x, char y) { return lower(x) == lower(y); });
}

static bool sorts_before(std::string_view a, std::string_view b) noexcept
{
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(),
                                        [](char x, char y) { return lower(x) < lower(y); });
}

static std::string plain_text(const std::wstring& text)
{
    std::string plain;
    for (const wchar_t letter : text)
        plain += letter >= L' ' && letter <= L'~' ? static_cast<char>(letter) : '?';
    return plain;
}

static std::optional<std::string> read_text(const fs::path& path)
{
    std::error_code error;
    const auto size = fs::file_size(path, error);
    if (error || size > largest_profile)
        return std::nullopt;
    std::ifstream file(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(file), {}};
    if (file.bad())
        return std::nullopt;
    return text;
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

static std::string file_name(std::string_view name)
{
    return (reserved_by_windows(name) ? "Profile " : "") + std::string(name) + ".json";
}

static std::string numbered(std::string_view name, int number)
{
    const auto suffix = ' ' + std::to_string(number);
    return clean_name(name.substr(0, longest_profile_name - suffix.size())) + suffix;
}

void ProfileLibrary::warn(const fs::path& file, std::string_view problem)
{
    if (reported.insert(file).second)
        warnings.push_back("Veyron: skipped profile " + plain_text(file.filename().wstring()).substr(0, 60) + ", " +
                           std::string(problem));
}

std::vector<std::string> ProfileLibrary::take_warnings()
{
    return std::exchange(warnings, {});
}

fs::path ProfileLibrary::file(int index) const
{
    return found.at(index) ? files[static_cast<std::size_t>(index)] : fs::path{};
}

bool ProfileLibrary::open_folder() const
{
    std::error_code error;
    fs::create_directories(directory, error);
    return !directory.empty() && fs::is_directory(directory, error);
}

bool ProfileLibrary::name_taken(std::string_view name) const noexcept
{
    return std::any_of(found.profiles.begin(), found.profiles.begin() + found.count,
                       [name](const Profile& profile) { return same_name(profile.name(), name); });
}

std::string ProfileLibrary::free_name(std::string_view wanted) const
{
    std::string name(wanted);
    for (int number = 2; name_taken(name); ++number)
        name = numbered(wanted, number);
    return name;
}

void ProfileLibrary::refresh()
{
    found = {};
    files.clear();
    std::vector<fs::path> candidates;
    std::error_code error;
    for (fs::directory_iterator entry(directory, error), end; !error && entry != end; entry.increment(error)) {
        std::error_code unreadable;
        if (entry->path().extension() == L".json" && entry->is_regular_file(unreadable))
            candidates.push_back(entry->path());
        if (candidates.size() == most_files_checked)
            break;
    }
    std::sort(candidates.begin(), candidates.end());

    std::vector<std::pair<Profile, fs::path>> profiles;
    for (const auto& path : candidates) {
        const auto text = read_text(path);
        auto profile = text ? read_profile(*text) : std::nullopt;
        if (!profile) {
            warn(path, "it is not a Veyron profile");
            continue;
        }
        if (found.count == ProfileList::capacity) {
            warn(path, "there are already 20");
            continue;
        }
        auto name = std::string(profile->name());
        if (name.empty())
            name = clean_name(plain_text(path.stem().wstring()));
        profile->rename(free_name(name.empty() ? "Profile" : name));
        found.profiles[found.count++] = *profile;
        profiles.emplace_back(*profile, path);
    }
    std::sort(profiles.begin(), profiles.end(),
              [](const auto& a, const auto& b) { return sorts_before(a.first.name(), b.first.name()); });
    for (std::size_t i = 0; i < profiles.size(); ++i) {
        found.profiles[i] = profiles[i].first;
        files.push_back(profiles[i].second);
    }
}

ToolResult ProfileLibrary::add(std::string_view wanted, const Setup& setup, int& index)
{
    refresh();
    if (found.count == ProfileList::capacity)
        return ToolResult::profiles_full;
    if (!open_folder())
        return ToolResult::profile_failed;

    const auto cleaned = clean_name(wanted);
    Profile profile;
    profile.setup = setup;
    fs::path path;
    std::error_code error;
    for (int number = 1; path.empty() || fs::exists(path, error); ++number) {
        if (cleaned.empty())
            profile.rename("Profile " + std::to_string(number));
        else
            profile.rename(number == 1 ? cleaned : numbered(cleaned, number));
        path = name_taken(profile.name()) ? fs::path{} : directory / file_name(profile.name());
    }
    if (!write_file(path, write_profile(profile), Existing::keep))
        return ToolResult::profile_failed;

    refresh();
    const auto saved = std::find(files.begin(), files.end(), path);
    index = saved == files.end() ? -1 : static_cast<int>(saved - files.begin());
    return ToolResult::profile_saved;
}

ToolResult ProfileLibrary::overwrite(int index, const Setup& setup)
{
    if (!found.at(index))
        return ToolResult::profile_failed;
    auto changed = *found.at(index);
    changed.setup = setup;
    if (!write_file(file(index), write_profile(changed), Existing::replace))
        return ToolResult::profile_failed;
    found.profiles[static_cast<std::size_t>(index)] = changed;
    return ToolResult::profile_saved;
}

ToolResult ProfileLibrary::remove(int index)
{
    std::error_code error;
    if (!found.at(index) || !fs::remove(file(index), error))
        return ToolResult::profile_failed;
    const auto first = found.profiles.begin();
    std::move(first + index + 1, first + found.count, first + index);
    found.profiles[--found.count] = {};
    files.erase(files.begin() + index);
    return ToolResult::profile_deleted;
}

}
