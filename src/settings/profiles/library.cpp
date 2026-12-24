#include "library.hpp"
#include "settings/file.hpp"
#include "settings/named_files.hpp"

#include <algorithm>
#include <system_error>
#include <utility>

namespace veyron {

namespace fs = std::filesystem;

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
    std::vector<std::pair<Profile, fs::path>> profiles;
    for (const auto& path : json_files(directory)) {
        const auto text = read_named_file(path);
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
    if (!make_folder(directory))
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
        path = name_taken(profile.name()) ? fs::path{} : directory / json_file_name(profile.name(), "Profile");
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
