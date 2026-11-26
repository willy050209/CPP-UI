// filepath: src/text/BiDiAnalyzer.cpp
/**
 * @file BiDiAnalyzer.cpp
 * @brief Implements bidirectional text analysis and Unicode script segmenting
 *        for mixed LTR/RTL runs and base direction detection.
 *        實作雙向文字分析與 Unicode 文字區段切分，支援混合 LTR/RTL 區段與基礎方向偵測。
 */

#include "ui/text/BiDiAnalyzer.hpp"
#include "FallbackFontMetrics.hpp"
#include <cstddef>
#include <cstdint>

namespace cppui {
namespace text {

namespace {

/// <summary>
/// Checks whether a Unicode codepoint is a strong RTL character (Hebrew, Arabic, Syriac, etc.).
/// 判定 Unicode 碼點是否為強 RTL 字元 (希伯來文、阿拉伯文、敘利亞文等)。
/// </summary>
/// <param name="cp">32-bit Unicode codepoint. / 32 位元 Unicode 碼點。</param>
/// <returns>True if strong RTL, false otherwise. / 若為強 RTL 字元傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto IsRtlCodePoint(const std::uint32_t cp) noexcept -> bool {
    // Hebrew: 0x0590 ~ 0x05FF / 希伯來文
    if (cp >= 0x0590U && cp <= 0x05FFU) {
        return true;
    }
    // Arabic: 0x0600 ~ 0x08FF / 阿拉伯文
    if (cp >= 0x0600U && cp <= 0x08FFU) {
        return true;
    }
    // Arabic Presentation Forms A & B: 0xFB50 ~ 0xFDFF, 0xFE70 ~ 0xFEFF / 阿拉伯文展示形式 A & B
    if (cp >= 0xFB50U && cp <= 0xFDFFU) {
        return true;
    }
    if (cp >= 0xFE70U && cp <= 0xFEFFU) {
        return true;
    }
    return false;
}

/// <summary>
/// Checks whether a Unicode codepoint is a strong LTR character (Latin, Greek, Cyrillic, CJK, etc.).
/// 判定是否為強 LTR 字元 (拉丁、希臘、西里爾、中日韓等)。
/// </summary>
/// <param name="cp">32-bit Unicode codepoint. / 32 位元 Unicode 碼點。</param>
/// <returns>True if strong LTR, false otherwise. / 若為強 LTR 字元傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto IsLtrCodePoint(const std::uint32_t cp) noexcept -> bool {
    if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z')) {
        return true;
    }
    // Extended Latin, Greek, Cyrillic / 擴充拉丁、希臘、西里爾
    if (cp >= 0x00C0U && cp <= 0x02AFU) {
        return true;
    }
    if (cp >= 0x0370U && cp <= 0x052FU) {
        return true;
    }
    // CJK Unified Ideographs / CJK 統一表意文字
    if (cp >= 0x4E00U && cp <= 0x9FFFU) {
        return true;
    }
    if (cp >= 0x3400U && cp <= 0x4DBFU) {
        return true;
    }
    // Japanese Hiragana, Katakana, and Hangul syllables / 日文平假名、片假名、韓文音節
    if (cp >= 0x3040U && cp <= 0x30FFU) {
        return true;
    }
    if (cp >= 0xAC00U && cp <= 0xD7AFU) {
        return true;
    }
    return false;
}

/// <summary>
/// Constructs a BiDiRun descriptor from range bounds and direction flag.
/// 依區間邊界與方向旗標建構 BiDiRun 描述結構。
/// </summary>
/// <param name="start">Start byte index. / 起始位元組索引。</param>
/// <param name="length">Run byte length. / 切片位元組長度。</param>
/// <param name="isRtl">Whether the run flows right-to-left. / 是否為由右至左流向。</param>
/// <returns>Initialized BiDiRun. / 初始化完成之 BiDiRun。</returns>
COMPAT_NODISCARD auto MakeBiDiRun(
    const std::size_t start,
    const std::size_t length,
    const bool isRtl
) noexcept -> BiDiRun {
    BiDiRun run;
    run.startIndex = start;
    run.length = length;
    run.embeddingLevel = isRtl ? std::uint8_t{1} : std::uint8_t{0};
    run.isRtl = isRtl;
    return run;
}

} // anonymous namespace

/// <summary>
/// Private Pimpl implementation of BiDiAnalyzer.
/// BiDiAnalyzer 之私有 Pimpl 實作結構。
/// </summary>
struct BiDiAnalyzer::Impl {
    /// <summary>
    /// Segments UTF-8 text into directional BiDi runs.
    /// 將 UTF-8 文字切分為具方向性的 BiDi 切片。
    /// </summary>
    /// <param name="text">UTF-8 input text view. / UTF-8 輸入文字視圖。</param>
    /// <param name="defaultDir">Default paragraph base direction. / 預設段落基礎方向。</param>
    /// <returns>List of BiDiRun segments. / BiDiRun 切片清單。</returns>
    COMPAT_NODISCARD auto Analyze(
        const compat::string_view text,
        const BiDiDirection defaultDir
    ) const -> std::vector<BiDiRun> {
        std::vector<BiDiRun> runs;
        if (text.empty()) {
            return runs;
        }

        bool inRtl = (defaultDir == BiDiDirection::RightToLeft);
        std::size_t runStart = 0;
        std::size_t pos = 0;

        while (pos < text.size()) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                text.data() + pos, text.size() - pos, bytes);
            if (bytes == 0) {
                break;
            }

            const bool isRtlChar = IsRtlCodePoint(cp);
            const bool isLtrChar = IsLtrCodePoint(cp);

            if (isRtlChar && !inRtl) {
                // Transition from LTR to RTL / 由 LTR 切換為 RTL
                if (pos > runStart) {
                    runs.push_back(MakeBiDiRun(runStart, pos - runStart, false));
                }
                runStart = pos;
                inRtl = true;
            } else if (isLtrChar && inRtl) {
                // Transition from RTL to LTR / 由 RTL 切換為 LTR
                if (pos > runStart) {
                    runs.push_back(MakeBiDiRun(runStart, pos - runStart, true));
                }
                runStart = pos;
                inRtl = false;
            }

            pos += bytes;
        }

        if (pos > runStart) {
            runs.push_back(MakeBiDiRun(runStart, pos - runStart, inRtl));
        }

        return runs;
    }

    /// <summary>
    /// Detects whether a paragraph is LTR, RTL, or Mixed.
    /// 偵測段落為 LTR、RTL 或混合方向。
    /// </summary>
    /// <param name="text">UTF-8 input text view. / UTF-8 輸入文字視圖。</param>
    /// <returns>Detected base direction. / 偵測得出之基礎方向。</returns>
    COMPAT_NODISCARD auto DetectBaseDirection(const compat::string_view text) const -> BiDiDirection {
        bool hasLtr = false;
        bool hasRtl = false;
        std::size_t pos = 0;

        while (pos < text.size()) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                text.data() + pos, text.size() - pos, bytes);
            if (bytes == 0) {
                break;
            }

            if (IsRtlCodePoint(cp)) {
                hasRtl = true;
            } else if (IsLtrCodePoint(cp)) {
                hasLtr = true;
            }

            if (hasLtr && hasRtl) {
                return BiDiDirection::Mixed;
            }
            pos += bytes;
        }

        if (hasRtl) {
            return BiDiDirection::RightToLeft;
        }
        return BiDiDirection::LeftToRight;
    }
};

BiDiAnalyzer::BiDiAnalyzer() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
BiDiAnalyzer::~BiDiAnalyzer() = default;

auto BiDiAnalyzer::Analyze(
    const compat::string_view text,
    const BiDiDirection defaultDir
) const -> std::vector<BiDiRun> {
    if (m_impl) {
        return m_impl->Analyze(text, defaultDir);
    }
    return {};
}

auto BiDiAnalyzer::DetectBaseDirection(const compat::string_view text) const -> BiDiDirection {
    if (m_impl) {
        return m_impl->DetectBaseDirection(text);
    }
    return BiDiDirection::LeftToRight;
}

} // namespace text
} // namespace cppui
