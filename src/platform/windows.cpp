#include "platform.hpp"

#include <windows.h>

namespace veyron {

std::filesystem::path settings_path()
{
    static const wchar_t anchor = 0;
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            &anchor, &module))
        return {};
    std::wstring name(32768, L'\0');
    const auto count = GetModuleFileNameW(module, name.data(), static_cast<DWORD>(name.size()));
    if (!count || count >= name.size())
        return {};
    name.resize(count);
    auto directory = std::filesystem::path(name).parent_path();
    if (directory.filename() == L".vise-hot")
        directory = directory.parent_path();
    return directory / L"Veyron.ini";
}

bool focused() noexcept
{
    DWORD process = 0;
    const HWND window = GetForegroundWindow();
    return window && GetWindowThreadProcessId(window, &process) &&
           process == GetCurrentProcessId() && !IsIconic(window);
}

bool uses_miles() noexcept
{
    DWORD system = 0;
    const int read = GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IMEASURE | LOCALE_RETURN_NUMBER,
                                     reinterpret_cast<wchar_t*>(&system), sizeof(system) / sizeof(wchar_t));
    return read && system == 1;
}

bool key_held(int key) noexcept
{
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

bool thread_started_by(const wchar_t* module) noexcept
{
    using ThreadQuery = LONG(NTAPI*)(HANDLE, int, void*, ULONG, ULONG*);
    constexpr int start_address = 9;
    const HMODULE expected = GetModuleHandleW(module);
    const HMODULE system = GetModuleHandleW(L"ntdll.dll");
    if (!expected || !system)
        return false;
    const auto query = reinterpret_cast<ThreadQuery>(GetProcAddress(system, "NtQueryInformationThread"));
    void* start = nullptr;
    HMODULE owner = nullptr;
    return query && query(GetCurrentThread(), start_address, &start, sizeof(start), nullptr) >= 0 &&
           GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              static_cast<LPCWSTR>(start), &owner) &&
           owner == expected;
}

std::uint64_t now_ms() noexcept
{
    return GetTickCount64();
}

}
