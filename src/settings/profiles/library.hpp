#pragma once

#include "profile.hpp"
#include "gameplay/result.hpp"

#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace veyron {

class ProfileLibrary {
public:
    ProfileLibrary() = default;
    explicit ProfileLibrary(std::filesystem::path folder) : directory(std::move(folder)) {}

    void refresh();
    ToolResult add(std::string_view name, const Setup& setup, int& index);
    ToolResult overwrite(int index, const Setup& setup);
    ToolResult remove(int index);

    const ProfileList& list() const noexcept { return found; }
    const std::filesystem::path& folder() const noexcept { return directory; }
    std::filesystem::path file(int index) const;
    std::vector<std::string> take_warnings();

private:
    bool open_folder() const;
    bool name_taken(std::string_view name) const noexcept;
    std::string free_name(std::string_view wanted) const;
    void warn(const std::filesystem::path& file, std::string_view problem);

    std::filesystem::path directory;
    ProfileList found;
    std::vector<std::filesystem::path> files;
    std::set<std::filesystem::path> reported;
    std::vector<std::string> warnings;
};

}
