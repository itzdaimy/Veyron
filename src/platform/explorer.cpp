#include "platform.hpp"

#include <windows.h>

namespace veyron {

static bool run_explorer(const std::wstring& arguments)
{
    std::wstring program(MAX_PATH, L'\0');
    const auto length = GetWindowsDirectoryW(program.data(), static_cast<UINT>(program.size()));
    if (!length || length >= program.size())
        return false;
    program.resize(length);
    program += L"\\explorer.exe";

    std::wstring command = L"\"" + program + L"\" " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup,
                        &process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

bool open_folder(const std::filesystem::path& folder)
{
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    return std::filesystem::is_directory(folder, error) && run_explorer(L"\"" + folder.wstring() + L"\"");
}

bool show_file(const std::filesystem::path& file)
{
    std::error_code error;
    return std::filesystem::is_regular_file(file, error) && run_explorer(L"/select,\"" + file.wstring() + L"\"");
}

}
