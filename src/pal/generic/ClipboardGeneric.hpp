// filepath: src/pal/generic/ClipboardGeneric.hpp
/**
 * @file ClipboardGeneric.hpp
 * @brief Declares the generic thread-safe in-memory clipboard implementation for fallback and headless testing.
 *        宣告用於無頭測試與平台備援之執行緒安全純記憶體通用剪貼簿實作。
 */

#pragma once

#include <mutex>
#include <string>
#include "ui/pal/IClipboard.hpp"

namespace cppui {
namespace pal {

/// <summary>
/// Generic in-memory thread-safe clipboard implementation used for headless testing or unsupported platforms.
/// 通用記憶體剪貼簿實作 (ClipboardGeneric)，用於無頭測試 (Headless) 或平台剪貼簿未支援時之備援。
/// </summary>
class ClipboardGeneric : public IClipboard {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ClipboardGeneric() = default;

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ClipboardGeneric() override = default;

    /// <summary>
    /// Queries whether stored text is non-empty.
    /// 查詢是否包含文字。
    /// </summary>
    /// <returns>True if non-empty text is stored. / 若包含文字傳回 true。</returns>
    COMPAT_NODISCARD auto ContainsText() const -> bool override;

    /// <summary>
    /// Retrieves the stored UTF-8 text.
    /// 取得記憶體中之文字。
    /// </summary>
    /// <returns>Stored UTF-8 string. / UTF-8 字串。</returns>
    COMPAT_NODISCARD auto GetText() const -> std::string override;

    /// <summary>
    /// Stores UTF-8 text in memory.
    /// 設定文字至記憶體。
    /// </summary>
    /// <param name="text">UTF-8 string view to store. / 字串視圖。</param>
    auto SetText(compat::string_view text) -> void override;

    /// <summary>
    /// Clears the stored text.
    /// 清空文字。
    /// </summary>
    auto Clear() -> void override;

private:
    // Mutex guarding concurrent clipboard access / 保護剪貼簿並行存取的互斥鎖
    mutable std::mutex m_mutex;
    // In-memory UTF-8 text storage / 記憶體內 UTF-8 文字儲存區
    std::string m_text;
};

} // namespace pal
} // namespace cppui
