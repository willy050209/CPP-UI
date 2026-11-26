// filepath: src/pal/win32/ClipboardWin32.cpp
/**
 * @file ClipboardWin32.cpp
 * @brief Implements the Win32 native clipboard with RAII clipboard locking and UTF-8/UTF-16 conversion.
 *        實作 Win32 原生剪貼簿，具備 RAII 剪貼簿鎖定與 UTF-8/UTF-16 編碼轉換。
 */

#if defined(_WIN32) || defined(WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "ClipboardWin32.hpp"
#include <cstddef>
#include <cstdint>
#include <cwchar>

namespace cppui {
namespace pal {

namespace {

/// <summary>
/// RAII guard for opening and closing the Win32 system clipboard with brief retry backoff.
/// 用於開啟與關閉 Win32 系統剪貼簿的 RAII 守衛，具備短暫重試機制。
/// </summary>
class ClipboardScope {
public:
    /// <summary>
    /// Attempts to open the system clipboard up to 10 times.
    /// 嘗試開啟系統剪貼簿，最多重試 10 次。
    /// </summary>
    ClipboardScope() {
        for (std::int32_t retry = 0; retry < 10; ++retry) {
            if (::OpenClipboard(nullptr) != FALSE) {
                m_opened = true;
                break;
            }
            ::Sleep(10);
        }
    }

    /// <summary>
    /// Closes the system clipboard if it was opened.
    /// 若已開啟系統剪貼簿則予以關閉。
    /// </summary>
    ~ClipboardScope() {
        if (m_opened) {
            ::CloseClipboard();
        }
    }

    ClipboardScope(const ClipboardScope&) = delete;
    auto operator=(const ClipboardScope&) -> ClipboardScope& = delete;

    /// <summary>
    /// Checks whether the clipboard handle was successfully acquired.
    /// 檢查是否成功開啟系統剪貼簿。
    /// </summary>
    /// <returns>True if opened. / 若已開啟傳回 true。</returns>
    COMPAT_NODISCARD auto IsOpened() const noexcept -> bool {
        return m_opened;
    }

private:
    // Whether OpenClipboard succeeded / 是否已成功開啟剪貼簿
    bool m_opened = false;
};

} // namespace

auto ClipboardWin32::ContainsText() const -> bool {
    if (::IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE) {
        return true;
    }
    return !m_fallbackText.empty();
}

auto ClipboardWin32::GetText() const -> std::string {
    const ClipboardScope scope;
    if (!scope.IsOpened()) {
        return m_fallbackText;
    }

    const HANDLE hData = ::GetClipboardData(CF_UNICODETEXT);
    if (!hData) {
        return m_fallbackText;
    }

    const auto* const wstr = static_cast<const wchar_t*>(::GlobalLock(hData));
    if (!wstr) {
        return m_fallbackText;
    }

    const int wlen = static_cast<int>(std::wcslen(wstr));
    if (wlen == 0) {
        ::GlobalUnlock(hData);
        return m_fallbackText;
    }

    const int utf8Len = ::WideCharToMultiByte(CP_UTF8, 0, wstr, wlen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) {
        ::GlobalUnlock(hData);
        return m_fallbackText;
    }

    std::string result(static_cast<std::size_t>(utf8Len), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, wstr, wlen, &result[0], utf8Len, nullptr, nullptr);

    ::GlobalUnlock(hData);
    return result;
}

auto ClipboardWin32::SetText(const compat::string_view text) -> void {
    m_fallbackText.assign(text.data(), text.size());
    const ClipboardScope scope;
    if (!scope.IsOpened()) {
        return;
    }

    ::EmptyClipboard();

    if (text.empty()) {
        return;
    }

    const int textLen = static_cast<int>(text.size());
    const int wlen = ::MultiByteToWideChar(CP_UTF8, 0, text.data(), textLen, nullptr, 0);
    if (wlen <= 0) {
        return;
    }

    const std::size_t allocBytes = (static_cast<std::size_t>(wlen) + 1) * sizeof(wchar_t);
    const HGLOBAL hGlobal = ::GlobalAlloc(GMEM_MOVEABLE, allocBytes);
    if (!hGlobal) {
        return;
    }

    auto* const dest = static_cast<wchar_t*>(::GlobalLock(hGlobal));
    if (!dest) {
        ::GlobalFree(hGlobal);
        return;
    }

    ::MultiByteToWideChar(CP_UTF8, 0, text.data(), textLen, dest, wlen);
    dest[wlen] = L'\0';
    ::GlobalUnlock(hGlobal);

    if (::SetClipboardData(CF_UNICODETEXT, hGlobal) == nullptr) {
        ::GlobalFree(hGlobal);
    }
}

auto ClipboardWin32::Clear() -> void {
    m_fallbackText.clear();
    const ClipboardScope scope;
    if (!scope.IsOpened()) {
        return;
    }
    ::EmptyClipboard();
}

} // namespace pal
} // namespace cppui

#endif // _WIN32
