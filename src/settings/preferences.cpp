#include "preferences.hpp"
#include "platform/platform.hpp"
#include "gameplay/toggles.hpp"

#include <windows.h>

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>

namespace veyron {

static bool parse_value(std::string_view text, int minimum, int maximum, std::uint8_t& value)
{
    int number = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    if (result.ec != std::errc{} || result.ptr != end ||
        number < minimum || number > maximum || number % 5 != 0)
        return false;
    value = static_cast<std::uint8_t>(number);
    return true;
}

static constexpr std::pair<std::string_view, Toggle> toggle_names[] = {
    {"god_mode", Toggle::god_mode},
    {"never_wanted", Toggle::never_wanted},
    {"infinite_stamina", Toggle::infinite_stamina},
    {"vehicle_god_mode", Toggle::vehicle_god_mode},
    {"auto_flip", Toggle::auto_flip}
};

static bool parse_toggles(std::string_view text, std::uint8_t& toggles)
{
    toggles = 0;
    while (!text.empty()) {
        const auto comma = text.find(',');
        const auto name = text.substr(0, comma);
        const auto match = std::find_if(std::begin(toggle_names), std::end(toggle_names),
                                        [&](const auto& entry) { return entry.first == name; });
        if (match == std::end(toggle_names) || (toggles & bit(match->second)))
            return false;
        toggles |= bit(match->second);
        if (comma == std::string_view::npos)
            break;
        text.remove_prefix(comma + 1);
        if (text.empty())
            return false;
    }
    return true;
}

static std::string toggle_list(std::uint8_t toggles)
{
    std::string list;
    for (const auto& [name, toggle] : toggle_names) {
        if (!(toggles & bit(toggle)))
            continue;
        if (!list.empty())
            list += ',';
        list += name;
    }
    return list;
}

static bool parse_switch(std::string_view text, bool& value)
{
    if (text != "0" && text != "1")
        return false;
    value = text == "1";
    return true;
}

Preferences load_preferences() noexcept
{
    try {
        std::ifstream file(settings_path());
        char line[128];
        Preferences result;
        bool scale = false;
        bool opacity = false;
        bool remember = false;
        bool toggles = false;
        if (!file.getline(line, sizeof(line)) || std::string_view(line) != "[Veyron]")
            return {};
        while (file.getline(line, sizeof(line))) {
            const std::string_view entry(line);
            if (entry.starts_with("scale=") && !scale)
                scale = parse_value(entry.substr(6), 80, 125, result.scale);
            else if (entry.starts_with("opacity=") && !opacity)
                opacity = parse_value(entry.substr(8), 60, 100, result.opacity);
            else if (entry.starts_with("remember_toggles=") && !remember && parse_switch(entry.substr(17), result.remember_toggles))
                remember = true;
            else if (entry.starts_with("toggles=") && !toggles && parse_toggles(entry.substr(8), result.toggles))
                toggles = true;
            else if (!entry.empty())
                return {};
        }
        if (file.eof() && !file.bad() && scale && opacity) {
            if (!result.remember_toggles)
                result.toggles = 0;
            return result;
        }
    } catch (...) {
        return {};
    }
    return {};
}

bool save_preferences(Preferences preferences) noexcept
{
    try {
        const auto path = settings_path();
        if (path.empty())
            return false;
        auto temp = path;
        temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        const auto saved = toggle_list(preferences.remember_toggles ? preferences.toggles : 0);
        char text[256];
        const int length = std::snprintf(text, sizeof(text),
                                         "[Veyron]\r\nscale=%d\r\nopacity=%d\r\nremember_toggles=%d\r\ntoggles=%s\r\n",
                                         preferences.scale, preferences.opacity,
                                         preferences.remember_toggles ? 1 : 0, saved.c_str());
        if (length <= 0 || length >= static_cast<int>(sizeof(text)))
            return false;
        HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;
        DWORD written = 0;
        const bool complete = WriteFile(file, text, length, &written, nullptr) && written == static_cast<DWORD>(length);
        const bool closed = CloseHandle(file) != 0;
        if (complete && closed && MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
            return true;
        DeleteFileW(temp.c_str());
    } catch (...) {
        return false;
    }
    return false;
}

}
