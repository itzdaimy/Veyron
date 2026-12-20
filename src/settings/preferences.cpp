#include "preferences.hpp"
#include "platform/platform.hpp"

#include <windows.h>

#include <charconv>
#include <cstdio>
#include <fstream>
#include <string_view>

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

Preferences load_preferences() noexcept
{
    try {
        std::ifstream file(settings_path());
        char line[128];
        Preferences result;
        bool scale = false;
        bool opacity = false;
        if (!file.getline(line, sizeof(line)) || std::string_view(line) != "[Veyron]")
            return {};
        while (file.getline(line, sizeof(line))) {
            const std::string_view entry(line);
            if (entry.starts_with("scale=") && !scale)
                scale = parse_value(entry.substr(6), 80, 125, result.scale);
            else if (entry.starts_with("opacity=") && !opacity)
                opacity = parse_value(entry.substr(8), 60, 100, result.opacity);
            else if (!entry.empty())
                return {};
        }
        if (file.eof() && !file.bad() && scale && opacity)
            return result;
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
        char text[64];
        const int length = std::snprintf(text, sizeof(text), "[Veyron]\r\nscale=%d\r\nopacity=%d\r\n",
                                         preferences.scale, preferences.opacity);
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
