#include "file.hpp"

#include <windows.h>

#include <string>

namespace veyron {

bool write_file(const std::filesystem::path& path, std::string_view text, Existing existing) noexcept
{
    try {
        auto temp = path;
        temp += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        const auto length = static_cast<DWORD>(text.size());
        HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;
        DWORD written = 0;
        const bool complete = WriteFile(file, text.data(), length, &written, nullptr) && written == length;
        const bool closed = CloseHandle(file) != 0;
        const DWORD flags = existing == Existing::replace ? MOVEFILE_REPLACE_EXISTING : 0;
        if (complete && closed && MoveFileExW(temp.c_str(), path.c_str(), flags))
            return true;
        DeleteFileW(temp.c_str());
    } catch (...) {
        return false;
    }
    return false;
}

}
