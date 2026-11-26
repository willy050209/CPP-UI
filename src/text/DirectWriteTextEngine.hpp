// filepath: src/text/DirectWriteTextEngine.hpp
/**
 * @file DirectWriteTextEngine.hpp
 * @brief Declares the Windows native DirectWrite text bridge engine for font format caching,
 *        metrics queries, UTF-8/UTF-16 transcoding, and IDWriteTextLayout creation.
 *        宣告 Windows 原生 DirectWrite 文字橋接中樞，提供字型格式快取、度量查詢、編碼轉換與原生排版建立。
 */

#pragma once

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwrite.h>
#endif

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/text/Font.hpp"
#include "ui/text/TextLayout.hpp"

namespace cppui {
namespace text {

#ifdef _WIN32

/// <summary>
/// Windows native DirectWrite bridge singleton managing factory lifetime and format caching.
/// Windows 原生 DirectWrite 橋接中樞，管理工廠生命週期與文字格式快取。
/// </summary>
class DirectWriteTextEngine {
public:
    /// <summary>
    /// Gets the global DirectWriteTextEngine singleton instance.
    /// 取得全域 DirectWriteTextEngine 單例實例。
    /// </summary>
    /// <returns>Reference to the DirectWriteTextEngine singleton. / DirectWriteTextEngine 單例引用。</returns>
    static auto Get() -> DirectWriteTextEngine&;

    /// <summary>
    /// Constructs the DirectWriteTextEngine and initializes the shared IDWriteFactory.
    /// 建構 DirectWriteTextEngine 並初始化共享的 IDWriteFactory。
    /// </summary>
    DirectWriteTextEngine();

    /// <summary>
    /// Destroys the DirectWriteTextEngine and releases all cached COM resources.
    /// 解構 DirectWriteTextEngine 並釋放所有快取的 COM 資源。
    /// </summary>
    ~DirectWriteTextEngine();

    // Non-copyable / 禁止複製
    DirectWriteTextEngine(const DirectWriteTextEngine&) = delete;
    auto operator=(const DirectWriteTextEngine&) -> DirectWriteTextEngine& = delete;

    /// <summary>
    /// Gets the underlying DirectWrite factory pointer.
    /// 取得底層 DirectWrite 工廠指標。
    /// </summary>
    /// <returns>Pointer to IDWriteFactory or nullptr if initialization failed. / IDWriteFactory 指標，若初始化失敗則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetFactory() const noexcept -> IDWriteFactory* { return m_factory; }

    /// <summary>
    /// Converts a UTF-8 string view to a UTF-16 std::wstring.
    /// 將 UTF-8 字串視圖轉換為 UTF-16 std::wstring。
    /// </summary>
    /// <param name="utf8Str">UTF-8 input view. / UTF-8 輸入字串視圖。</param>
    /// <returns>Converted UTF-16 string. / 轉換後之 UTF-16 字串。</returns>
    static auto Utf8ToUtf16(compat::string_view utf8Str) -> std::wstring;

    /// <summary>
    /// Converts a UTF-16 wide character buffer to a UTF-8 std::string.
    /// 將 UTF-16 寬字元緩衝區轉換為 UTF-8 std::string。
    /// </summary>
    /// <param name="utf16Str">Pointer to UTF-16 character buffer. / UTF-16 寬字元緩衝區指標。</param>
    /// <param name="length">Number of wide characters to convert. / 欲轉換之寬字元長度。</param>
    /// <returns>Converted UTF-8 string. / 轉換後之 UTF-8 字串。</returns>
    static auto Utf16ToUtf8(const wchar_t* utf16Str, std::size_t length) -> std::string;

    /// <summary>
    /// Retrieves a cached IDWriteTextFormat or creates a new one for the given descriptor.
    /// 依字型描述項取得快取或新建之 IDWriteTextFormat。
    /// </summary>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <returns>Pointer to cached IDWriteTextFormat or nullptr on failure. / 快取之 IDWriteTextFormat 指標，失敗傳回 nullptr。</returns>
    auto GetOrCreateTextFormat(const FontDescriptor& font) -> IDWriteTextFormat*;

    /// <summary>
    /// Queries font metrics using DirectWrite or falls back to estimated metrics.
    /// 透過 DirectWrite 查詢字型度量，若失敗則退回估算度量。
    /// </summary>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <returns>Measured or estimated FontMetrics. / 測量或估算得出之 FontMetrics。</returns>
    auto GetFontMetrics(const FontDescriptor& font) -> FontMetrics;

    /// <summary>
    /// Creates a native IDWriteTextLayout configured with alignment, wrapping, and trimming.
    /// 建立並組態包含對齊、折行與修剪設定之原生 IDWriteTextLayout。
    /// </summary>
    /// <param name="text">UTF-8 text string view. / UTF-8 文字視圖。</param>
    /// <param name="font">Font descriptor. / 字型描述項。</param>
    /// <param name="maxWidth">Maximum layout width. / 最大排版寬度。</param>
    /// <param name="maxHeight">Maximum layout height. / 最大排版高度。</param>
    /// <param name="alignment">Horizontal alignment mode. / 水平對齊方式。</param>
    /// <param name="wrapping">Word wrapping mode. / 自動折行策略。</param>
    /// <param name="trimming">Overflow trimming mode. / 超出邊界修剪策略。</param>
    /// <returns>Newly created IDWriteTextLayout pointer (caller owns release) or nullptr. / 新建立之 IDWriteTextLayout 指標 (呼叫端負責 Release)，失敗傳回 nullptr。</returns>
    auto CreateNativeTextLayout(
        compat::string_view text,
        const FontDescriptor& font,
        float maxWidth,
        float maxHeight,
        TextAlignment alignment,
        TextWrapping wrapping,
        TextTrimming trimming
    ) -> IDWriteTextLayout*;

private:
    IDWriteFactory*                                    m_factory = nullptr; // Shared DirectWrite factory / 共享 DirectWrite 工廠
    std::unordered_map<std::string, IDWriteTextFormat*> m_formatCache;      // Cached text formats by key / 依鍵值快取之文字格式表
};

#endif // _WIN32

} // namespace text
} // namespace cppui
