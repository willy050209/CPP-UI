// filepath: include/ui/pal/IClipboard.hpp
/**
 * @file IClipboard.hpp
 * @brief Declares the IClipboard interface and Clipboard static facade for system clipboard interactions.
 *        宣告用於系統剪貼簿互動之 IClipboard 介面與 Clipboard 靜態門面類別。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Platform-native clipboard interface providing plain-text query, read, write, and clear operations.
/// 平台原生剪貼簿介面 (IClipboard)，提供純文字之查詢、取得、設定與清空操作。
/// </summary>
class IClipboard {
public:
    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~IClipboard() = default;

    /// <summary>
    /// Queries whether the clipboard currently contains plain-text content.
    /// 查詢剪貼簿目前是否包含純文字內容。
    /// </summary>
    /// <returns>True if text is available; otherwise false. / 若包含文字傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD virtual auto ContainsText() const -> bool = 0;

    /// <summary>
    /// Retrieves UTF-8 encoded plain-text content from the clipboard.
    /// 自剪貼簿取得純文字內容 (UTF-8 編碼)。
    /// </summary>
    /// <returns>Clipboard text string, or an empty string if none is available. / 文字字串，若無文字傳回空字串。</returns>
    COMPAT_NODISCARD virtual auto GetText() const -> std::string = 0;

    /// <summary>
    /// Writes UTF-8 encoded plain-text content to the clipboard.
    /// 設定純文字內容至剪貼簿 (UTF-8 編碼)。
    /// </summary>
    /// <param name="text">UTF-8 string view to store. / 欲設定之字串視圖。</param>
    virtual auto SetText(compat::string_view text) -> void = 0;

    /// <summary>
    /// Clears the clipboard content.
    /// 清空剪貼簿內容。
    /// </summary>
    virtual auto Clear() -> void = 0;
};

/// <summary>
/// Global system clipboard static facade that delegates operations to the active platform implementation.
/// 全域系統剪貼簿靜態門面 (Clipboard)，自動轉發操作至當前運行平台之原生剪貼簿實作。
/// </summary>
class Clipboard {
public:
    /// <summary>
    /// Queries whether the system clipboard currently contains plain text.
    /// 查詢系統剪貼簿是否包含純文字。
    /// </summary>
    /// <returns>True if text is present. / 若包含文字傳回 true。</returns>
    COMPAT_NODISCARD static auto ContainsText() -> bool;

    /// <summary>
    /// Reads UTF-8 plain text from the system clipboard.
    /// 自系統剪貼簿讀取 UTF-8 純文字。
    /// </summary>
    /// <returns>Clipboard text string. / 文字字串。</returns>
    COMPAT_NODISCARD static auto GetText() -> std::string;

    /// <summary>
    /// Writes UTF-8 plain text to the system clipboard.
    /// 寫入 UTF-8 純文字至系統剪貼簿。
    /// </summary>
    /// <param name="text">UTF-8 string view to write. / 字串視圖。</param>
    static auto SetText(compat::string_view text) -> void;

    /// <summary>
    /// Clears the system clipboard.
    /// 清空系統剪貼簿。
    /// </summary>
    static auto Clear() -> void;

    /// <summary>
    /// Overrides the active clipboard implementation (useful for unit tests or custom environments).
    /// 設定自訂剪貼簿實作 (用於單元測試或特殊環境替換)。
    /// </summary>
    /// <param name="customClipboard">Custom clipboard instance, or nullptr to restore the platform default. / 自訂剪貼簿指標，傳入 nullptr 恢復預設。</param>
    static auto SetCustomClipboard(std::shared_ptr<IClipboard> customClipboard) -> void;

    /// <summary>
    /// Retrieves the currently active IClipboard interface pointer.
    /// 取得目前使用中之原生 IClipboard 介面指標。
    /// </summary>
    /// <returns>Pointer to the active IClipboard instance. / 目前作用中之 IClipboard 指標。</returns>
    COMPAT_NODISCARD static auto GetCurrent() -> IClipboard*;
};

} // namespace pal
} // namespace cppui
