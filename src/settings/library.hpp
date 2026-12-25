#pragma once

#include "file.hpp"
#include "named_files.hpp"
#include "gameplay/result.hpp"

#include <algorithm>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace veyron {

template <typename Kind>
class Library {
public:
    using File = typename Kind::File;
    using Value = typename Kind::Value;

    Library() = default;
    explicit Library(std::filesystem::path location) : directory(std::move(location)) {}

    void refresh()
    {
        entries.clear();
        for (const auto& path : json_files(directory)) {
            const auto text = read_named_file(path);
            auto file = text ? Kind::read(*text) : std::nullopt;
            if (!file) {
                warn(path, "it is not " + std::string(Kind::expected));
                continue;
            }
            if (entries.size() == Kind::capacity) {
                warn(path, "there are already " + std::to_string(Kind::capacity));
                continue;
            }
            const auto wanted = file->name.empty() ? Kind::usual_name(*file.*Kind::value) : file->name;
            file->name = wanted;
            for (int number = 2; name_taken(file->name); ++number)
                file->name = numbered(wanted, number);
            entries.push_back({std::move(*file), path});
        }
        std::sort(entries.begin(), entries.end(),
                  [](const Entry& a, const Entry& b) { return sorts_before(a.file.name, b.file.name); });
    }

    ToolResult save(const Value& value, int& index)
    {
        refresh();
        if (entries.size() == Kind::capacity)
            return Kind::full;
        std::filesystem::path path;
        const auto result = store(Kind::usual_name(value), value, path);
        if (result == Kind::saved) {
            refresh();
            index = position(path);
        }
        return result;
    }

    ToolResult replace(int index, const Value& value)
    {
        auto* entry = at(index);
        if (!entry || !write_file(entry->path, Kind::write(entry->file.name, value), Existing::replace))
            return Kind::failed;
        entry->file.*Kind::value = value;
        return Kind::saved;
    }

    ToolResult rename(int index, std::string_view wanted, int& moved)
    {
        auto* entry = at(index);
        if (!entry)
            return Kind::failed;
        const auto name = clean_name(wanted);
        const auto& value = entry->file.*Kind::value;
        moved = index;
        if (name.empty() || name == entry->file.name)
            return ToolResult::none;
        const auto before = entry->path;
        if (same_name(name, entry->file.name)) {
            if (!write_file(before, Kind::write(name, value), Existing::replace))
                return Kind::failed;
            entry->file.name = name;
            return Kind::renamed;
        }
        std::filesystem::path path;
        if (store(name, value, path) != Kind::saved)
            return Kind::failed;
        std::error_code error;
        std::filesystem::remove(before, error);
        refresh();
        moved = position(path);
        return error ? Kind::failed : Kind::renamed;
    }

    ToolResult remove(int index)
    {
        std::error_code error;
        const auto* entry = at(index);
        if (!entry || !std::filesystem::remove(entry->path, error))
            return Kind::failed;
        entries.erase(entries.begin() + index);
        return Kind::deleted;
    }

    const Value* value(int index) const noexcept
    {
        const auto* entry = at(index);
        return entry ? &(entry->file.*Kind::value) : nullptr;
    }

    std::vector<std::string> take_warnings() { return std::exchange(warnings, {}); }

protected:
    struct Entry {
        File file;
        std::filesystem::path path;
    };

    const std::vector<Entry>& all() const noexcept { return entries; }

private:
    const Entry* at(int index) const noexcept
    {
        return index >= 0 && index < static_cast<int>(entries.size()) ? &entries[static_cast<std::size_t>(index)]
                                                                      : nullptr;
    }

    Entry* at(int index) noexcept { return const_cast<Entry*>(std::as_const(*this).at(index)); }

    bool name_taken(std::string_view name) const noexcept
    {
        return std::any_of(entries.begin(), entries.end(),
                           [name](const Entry& entry) { return same_name(entry.file.name, name); });
    }

    int position(const std::filesystem::path& path) const noexcept
    {
        const auto found = std::find_if(entries.begin(), entries.end(),
                                        [&](const Entry& entry) { return entry.path == path; });
        return found == entries.end() ? -1 : static_cast<int>(found - entries.begin());
    }

    ToolResult store(std::string_view wanted, const Value& value, std::filesystem::path& path)
    {
        if (!make_folder(directory))
            return Kind::failed;
        std::string name(wanted);
        std::error_code error;
        path = directory / json_file_name(name, Kind::prefix);
        for (int number = 2; name_taken(name) || std::filesystem::exists(path, error); ++number) {
            name = numbered(wanted, number);
            path = directory / json_file_name(name, Kind::prefix);
        }
        return write_file(path, Kind::write(name, value), Existing::keep) ? Kind::saved : Kind::failed;
    }

    void warn(const std::filesystem::path& file, std::string_view problem)
    {
        if (reported.insert(file).second)
            warnings.push_back("Veyron: skipped " + std::string(Kind::noun) + ' ' +
                               plain_text(file.filename().wstring()).substr(0, 60) + ", " + std::string(problem));
    }

    std::filesystem::path directory;
    std::vector<Entry> entries;
    std::set<std::filesystem::path> reported;
    std::vector<std::string> warnings;
};

}
