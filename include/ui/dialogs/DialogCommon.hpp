// filepath: include/ui/dialogs/DialogCommon.hpp
/**
 * @file DialogCommon.hpp
 * @brief Defines shared dialog enumerations, data structures, pure utility functions, and global backend manager.
 *        定義對話框模組共用列舉、資料結構、純函數工具與全域後端管理者。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/app/FormEventArgs.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace cppui {
namespace dialogs {

/// <summary>
/// Enumeration of message box button combinations.
/// 訊息方塊按鈕選項列舉。
/// </summary>
enum class MessageBoxButtons : std::uint8_t {
    OK,
    OKCancel,
    YesNo,
    YesNoCancel,
    RetryCancel,
    AbortRetryIgnore
};

/// <summary>
/// Enumeration of message box icon appearances.
/// 訊息方塊圖示外觀選項列舉。
/// </summary>
enum class MessageBoxIcon : std::uint8_t {
    None,
    Information,
    Warning,
    Error,
    Question
};

/// <summary>
/// Enumeration of message box default focused buttons.
/// 訊息方塊預設焦點按鈕列舉。
/// </summary>
enum class MessageBoxDefaultButton : std::uint8_t {
    Button1,
    Button2,
    Button3
};

/// <summary>
/// Enumeration of dialog execution backend modes.
/// 對話方塊執行後端模式列舉。
/// </summary>
enum class DialogBackendMode : std::uint8_t {
    Auto,      // Automatically select Native on Windows desktop GUI, otherwise BuiltIn Form / 自動判定：Windows GUI 桌面環境使用 Native，否則使用 BuiltIn Form
    Native,    // Force operating system native dialogs / 強制使用作業系統原生對話框
    BuiltIn    // Force pure CPPUI themed Form dialogs / 強制使用純 CPPUI Form 佈景主題對話框
};

/// <summary>
/// Structured representation of a single file filter entry.
/// 單一檔案篩選條件結構。
/// </summary>
struct FileFilterItem {
    // Human-readable description, e.g. "Text Files (*.txt)" / 描述文字，例如 "Text Files (*.txt)"
    std::string description;
    // Wildcard patterns, e.g. {"*.txt"} or {"*.jpg", "*.png"} / 樣式清單，例如 {"*.txt"} 或 {"*.jpg", "*.png"}
    std::vector<std::string> patterns;
};

/// <summary>
/// Pure static helper utility class for file dialog filter parsing, pattern matching, and formatting.
/// 檔案對話框輔助純函數工具類別 (Pure Static Functions)。
/// </summary>
class DialogUtilities {
public:
    /// <summary>
    /// Parses a pipe-delimited file filter string into structured items (e.g. "Text Files (*.txt)|*.txt|All Files (*.*)|*.*").
    /// 解析檔案篩選字串為結構化清單 (格式範例："Text Files (*.txt)|*.txt|All Files (*.*)|*.*")。
    /// </summary>
    /// <param name="filter">Filter format string view. / 標準格式之篩選字串視圖。</param>
    /// <returns>Vector of parsed FileFilterItem entries. / 結構化檔案篩選項目清單。</returns>
    COMPAT_NODISCARD static auto ParseFilterString(compat::string_view filter) -> std::vector<FileFilterItem>;

    /// <summary>
    /// Checks whether a filename matches a wildcard pattern (e.g. "*.txt" or "*.*").
    /// 檢查檔名是否符合通配符樣式 (例如 "*.txt" 或 "*.*")。
    /// </summary>
    /// <param name="fileName">Filename string view to check. / 欲檢驗之檔名字串視圖。</param>
    /// <param name="pattern">Single wildcard pattern string view. / 單一樣式字串視圖。</param>
    /// <returns>True if matched; otherwise false. / 若符合樣式傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto MatchesPattern(compat::string_view fileName, compat::string_view pattern) -> bool;

    /// <summary>
    /// Checks whether a filename matches any pattern in a FileFilterItem.
    /// 檢查檔名是否符合篩選項目的任一樣式。
    /// </summary>
    /// <param name="fileName">Filename string view to check. / 欲檢驗之檔名字串視圖。</param>
    /// <param name="item">File filter item. / 檔案篩選項目。</param>
    /// <returns>True if any pattern matches; otherwise false. / 若符合任一樣式傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto MatchesFilter(compat::string_view fileName, const FileFilterItem& item) -> bool;

    /// <summary>
    /// Appends a default file extension if the supplied file path does not already have one.
    /// 確保路徑附帶預設副檔名 (若使用者輸入之路徑未包含副檔名)。
    /// </summary>
    /// <param name="filePath">Original file path string view. / 原始檔案路徑字串視圖。</param>
    /// <param name="defaultExt">Default extension string view (with or without leading dot). / 預設副檔名字串視圖 (可包含或不包含開頭點號)。</param>
    /// <returns>File path with extension ensured. / 補齊副檔名後之路徑字串。</returns>
    COMPAT_NODISCARD static auto EnsureExtension(compat::string_view filePath, compat::string_view defaultExt) -> std::string;

    /// <summary>
    /// Formats a byte count into a human-readable size string (e.g. "1.20 MB", "450.0 KB").
    /// 格式化檔案位元組大小為易讀字串 (如 "1.20 MB", "450.0 KB")。
    /// </summary>
    /// <param name="bytes">File size in bytes. / 檔案位元組數。</param>
    /// <returns>Formatted human-readable file size string. / 易讀之檔案大小格式化字串。</returns>
    COMPAT_NODISCARD static auto FormatFileSize(std::uint64_t bytes) -> std::string;
};

/// <summary>
/// Global dialog backend policy manager (DialogManager).
/// 全域對話框服務管理者 (DialogManager)。
/// </summary>
class DialogManager {
public:
    /// <summary>
    /// Sets the global default dialog backend mode (default is Auto).
    /// 設定全域預設對話框後端模式 (預設為 Auto)。
    /// </summary>
    /// <param name="mode">DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</param>
    static auto SetDefaultBackendMode(DialogBackendMode mode) noexcept -> void;

    /// <summary>
    /// Gets the global default dialog backend mode.
    /// 取得全域預設對話框後端模式。
    /// </summary>
    /// <returns>DialogBackendMode enumeration value. / DialogBackendMode 列舉值。</returns>
    COMPAT_NODISCARD static auto GetDefaultBackendMode() noexcept -> DialogBackendMode;
};

} // namespace dialogs
} // namespace cppui
