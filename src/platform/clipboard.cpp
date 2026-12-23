#include "platform.hpp"

#include <windows.h>

#include <algorithm>
#include <cwchar>

namespace veyron {

namespace {

constexpr std::size_t longest_text = 64 * 1024;

class OpenedClipboard {
public:
    OpenedClipboard() noexcept
    {
        const HWND owner = focused() ? GetForegroundWindow() : nullptr;
        for (int attempt = 0; attempt < 5 && !opened; ++attempt) {
            if (attempt)
                Sleep(2);
            opened = OpenClipboard(owner) != 0;
        }
    }

    ~OpenedClipboard()
    {
        if (opened)
            CloseClipboard();
    }

    OpenedClipboard(const OpenedClipboard&) = delete;
    OpenedClipboard& operator=(const OpenedClipboard&) = delete;

    explicit operator bool() const noexcept { return opened; }

private:
    bool opened = false;
};

std::string narrow(std::wstring_view text)
{
    const int length = static_cast<int>(text.size());
    std::string result(static_cast<std::size_t>(WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0,
                                                                    nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(), static_cast<int>(result.size()), nullptr,
                        nullptr);
    return result;
}

std::wstring widen(std::string_view text)
{
    const int length = static_cast<int>(text.size());
    std::wstring result(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0)),
                        L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), length, result.data(), static_cast<int>(result.size()));
    return result;
}

}

std::optional<std::string> clipboard_text()
{
    const OpenedClipboard clipboard;
    if (!clipboard)
        return std::nullopt;
    const HANDLE data = GetClipboardData(CF_UNICODETEXT);
    const auto* text = data ? static_cast<const wchar_t*>(GlobalLock(data)) : nullptr;
    if (!text)
        return std::string{};
    const std::size_t room = std::min(GlobalSize(data) / sizeof(wchar_t), longest_text);
    std::string result;
    try {
        result = narrow({text, wcsnlen(text, room)});
    } catch (...) {
        GlobalUnlock(data);
        throw;
    }
    GlobalUnlock(data);
    return result;
}

bool copy_text(std::string_view text)
{
    const auto wide = widen(text);
    const HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (wide.size() + 1) * sizeof(wchar_t));
    if (!memory)
        return false;
    if (auto* target = static_cast<wchar_t*>(GlobalLock(memory))) {
        std::wmemcpy(target, wide.c_str(), wide.size() + 1);
        GlobalUnlock(memory);
        const OpenedClipboard clipboard;
        if (clipboard && EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory))
            return true;
    }
    GlobalFree(memory);
    return false;
}

}
