// filepath: src/text/FallbackFontMetrics.hpp
/**
 * @file FallbackFontMetrics.hpp
 * @brief Provides unified glyph metrics, UTF-8 codepoint decoding, and fullwidth scaling
 *        for cross-platform fallback text measurement and rendering.
 *        提供跨平台純 C++ 備援字型度量、UTF-8 碼點解碼與全形字元寬度計算輔助功能。
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include "compat/Compat.hpp"

namespace cppui {
namespace text {

/// <summary>
/// Cross-platform pure-C++ fallback bitmap font metrics structure.
/// 跨平台純 C++ 備援字型度量結構。
/// </summary>
struct FallbackFontMetrics {
    std::int32_t scale;      // Integer bitmap scale factor / 整數點陣放大倍率
    float        charWidth;  // Base halfwidth character advance / 半形字元基礎寬度
    float        charHeight; // Base character bitmap height / 字元點陣基礎高度
    float        ascent;     // Typographic ascent above baseline / 基線以上高度
    float        descent;    // Typographic descent below baseline / 基線以下深度
    float        lineGap;    // Inter-line gap / 行間距
    float        lineHeight; // Normalized line height / 標準化行高
    float        baseline;   // Baseline Y offset / 基線垂直偏移
};

/// <summary>
/// Stateless pure-function helper class for fallback font metrics and UTF-8 decoding.
/// 跨平台純 C++ 字型度量與 UTF-8 解碼純函數輔助類別。
/// </summary>
class FallbackFontHelper {
public:
    /// <summary>
    /// Computes consistent bitmap font metrics across platforms for a given font size.
    /// 依據指定字級大小計算跨平台一致之點陣字型度量數值。
    /// </summary>
    /// <param name="fontSize">Font size in DIPs/pixels. / 字型點陣/像素大小。</param>
    /// <returns>Populated FallbackFontMetrics structure. / 填妥之 FallbackFontMetrics 結構。</returns>
    COMPAT_NODISCARD static auto ComputeMetrics(float fontSize) noexcept -> FallbackFontMetrics {
        FallbackFontMetrics metrics{};
        // Standard UI sizes (<= 17px) use scale = 1 (8x8 bitmap font, 8px width matching 0.57x Latin ratio);
        // heading sizes (>= 18px) scale by an integer multiplier.
        // 標準 UI 字級 (<= 17px) 採用 scale = 1 (8x8 點陣字型，字寬 8px，契合標準拉丁字母 0.57x 比例)；
        // 標題字級 (>= 18px) 採用整數倍率放大。
        metrics.scale = (fontSize >= 18.0f)
            ? (std::max)(std::int32_t{1}, static_cast<std::int32_t>(std::round(fontSize / 10.0f)))
            : std::int32_t{1};
        metrics.charWidth  = 8.0f * static_cast<float>(metrics.scale);
        metrics.charHeight = 8.0f * static_cast<float>(metrics.scale);
        metrics.ascent     = std::round(fontSize * 0.8f);
        metrics.descent    = std::round(fontSize * 0.2f);
        metrics.lineGap    = (std::max)(0.0f, std::ceil(fontSize * 1.25f) - (metrics.ascent + metrics.descent));
        metrics.lineHeight = std::ceil(metrics.ascent + metrics.descent + metrics.lineGap);
        if (metrics.lineHeight < metrics.charHeight) {
            metrics.lineHeight = metrics.charHeight;
        }
        metrics.baseline = metrics.ascent;
        return metrics;
    }

    /// <summary>
    /// Decodes a single Unicode codepoint from a UTF-8 byte buffer.
    /// 自 UTF-8 二進位緩衝區解碼單一 Unicode 碼點 (Codepoint)。
    /// </summary>
    /// <param name="ptr">Pointer to UTF-8 byte sequence. / 字串二進位指標。</param>
    /// <param name="remaining">Number of remaining valid bytes. / 剩餘有效位元組數。</param>
    /// <param name="outBytes">Receives the byte length consumed by this codepoint. / 傳出此碼點佔用之位元組數。</param>
    /// <returns>Decoded 32-bit Unicode codepoint. / 解碼後之 32-bit Unicode 碼點數值。</returns>
    COMPAT_NODISCARD static auto DecodeUtf8(
        const char* ptr,
        std::size_t remaining,
        std::size_t& outBytes
    ) noexcept -> std::uint32_t {
        if (ptr == nullptr || remaining == 0) {
            outBytes = 0;
            return 0;
        }

        const std::uint8_t c0 = static_cast<std::uint8_t>(ptr[0]);
        if (c0 < 0x80U) {
            outBytes = 1;
            return c0;
        }
        if ((c0 & 0xE0U) == 0xC0U && remaining >= 2) {
            outBytes = 2;
            return (static_cast<std::uint32_t>(c0 & 0x1FU) << 6U) |
                   static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[1]) & 0x3FU);
        }
        if ((c0 & 0xF0U) == 0xE0U && remaining >= 3) {
            outBytes = 3;
            return (static_cast<std::uint32_t>(c0 & 0x0FU) << 12U) |
                   (static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[1]) & 0x3FU) << 6U) |
                   static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[2]) & 0x3FU);
        }
        if ((c0 & 0xF8U) == 0xF0U && remaining >= 4) {
            outBytes = 4;
            return (static_cast<std::uint32_t>(c0 & 0x07U) << 18U) |
                   (static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[1]) & 0x3FU) << 12U) |
                   (static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[2]) & 0x3FU) << 6U) |
                   static_cast<std::uint32_t>(static_cast<std::uint8_t>(ptr[3]) & 0x3FU);
        }

        outBytes = 1;
        return c0;
    }

    /// <summary>
    /// Determines whether a Unicode codepoint is a fullwidth or CJK ideograph character (occupying double column width).
    /// 判斷特定 Unicode 碼點是否為全形字元或 CJK 表意字元 (佔用雙倍欄寬)。
    /// </summary>
    /// <param name="cp">32-bit Unicode codepoint. / 32-bit Unicode 碼點。</param>
    /// <returns>True if fullwidth or CJK character, false otherwise. / 若為全形或 CJK 字元傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto IsFullwidth(std::uint32_t cp) noexcept -> bool {
        return (cp >= 0x4E00U && cp <= 0x9FFFU) ||
               (cp >= 0x3400U && cp <= 0x4DBFU) ||
               (cp >= 0x20000U && cp <= 0x2A6DFU) ||
               (cp >= 0x3000U && cp <= 0x303FU) || // CJK symbols and punctuation / CJK 符號與標點
               (cp >= 0x3040U && cp <= 0x30FFU) || // Japanese Kana / 日文假名
               (cp >= 0xAC00U && cp <= 0xD7AFU) || // Hangul syllables / 韓文音節
               (cp >= 0xFF00U && cp <= 0xFFEFU);   // Fullwidth ASCII and punctuation / 全形 ASCII 與標點
    }

    /// <summary>
    /// Computes the fallback horizontal advance width for a single Unicode codepoint.
    /// 計算單一 Unicode 碼點於備援等寬字型模型中的橫向推進寬度。
    /// </summary>
    /// <param name="cp">32-bit Unicode codepoint. / 32-bit Unicode 碼點。</param>
    /// <param name="metrics">Precomputed fallback metrics. / 預先計算之備援字型度量。</param>
    /// <returns>Horizontal advance width in DIPs/pixels. / 橫向推進寬度。</returns>
    COMPAT_NODISCARD static auto ComputeCharAdvance(
        std::uint32_t cp,
        const FallbackFontMetrics& metrics
    ) noexcept -> float {
        return IsFullwidth(cp) ? (metrics.charWidth * 2.0f) : metrics.charWidth;
    }
};

} // namespace text
} // namespace cppui
