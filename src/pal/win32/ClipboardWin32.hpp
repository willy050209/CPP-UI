// filepath: src/pal/win32/ClipboardWin32.hpp
/**
 * @file ClipboardWin32.hpp
 * @brief Declares the Win32 native clipboard implementation using the Windows Clipboard API.
 *        宣告使用 Windows Clipboard API 實作之 Win32 原生剪貼簿類別。
 */

#pragma once

#include <string>
#include "ui/pal/IClipboard.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Win32 native clipboard implementation wrapping the Windows Clipboard API with UTF-8/UTF-16 conversion.
/// Win32 原生剪貼簿實作 (ClipboardWin32)，封裝 Win32 Clipboard API 與 UTF-8/UTF-16 雙向轉換。
/// </summary>
class ClipboardWin32 : public IClipboard {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ClipboardWin32() = default;

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ClipboardWin32() override = default;

    /// <summary>
    /// Queries whether the Win32 clipboard contains Unicode text (CF_UNICODETEXT) or fallback text.
    /// 查詢剪貼簿是否包含文字 (CF_UNICODETEXT)。
    /// </summary>
    /// <returns>True if text is available. / 若包含文字傳回 true。</returns>
    COMPAT_NODISCARD auto ContainsText() const -> bool override;

    /// <summary>
    /// Reads UTF-16 Unicode text from the Win32 clipboard and converts it to UTF-8.
    /// 自 Win32 剪貼簿讀取 Unicode 文字並轉為 UTF-8。
    /// </summary>
    /// <returns>UTF-8 text string. / UTF-8 字串。</returns>
    COMPAT_NODISCARD auto GetText() const -> std::string override;

    /// <summary>
    /// Converts UTF-8 text to UTF-16 and writes it to the Win32 clipboard.
    /// 將 UTF-8 文字轉為 Unicode 並寫入 Win32 剪貼簿。
    /// </summary>
    /// <param name="text">UTF-8 string view to store. / 字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Clears the Win32 clipboard and internal fallback text.
    /// 清空 Win32 剪貼簿。
    /// </summary>
    auto Clear() -> void override;

private:
    // Fallback text cache used when OpenClipboard is unavailable / 當 OpenClipboard 失敗時使用的備援文字快取
    mutable std::string m_fallbackText;
};

} // namespace pal
} // namespace cppui
