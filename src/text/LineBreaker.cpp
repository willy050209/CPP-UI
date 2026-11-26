// filepath: src/text/LineBreaker.cpp
/**
 * @file LineBreaker.cpp
 * @brief Implements Unicode UAX #14 line break detection and word/CJK boundary analysis.
 *        實作遵循 Unicode UAX #14 規範之換行斷詞偵測與單詞/CJK 邊界分析。
 */

#include "ui/text/LineBreaker.hpp"
#include "FallbackFontMetrics.hpp"
#include <cstddef>
#include <cstdint>

namespace cppui {
namespace text {

namespace {

/// <summary>
/// Checks whether a codepoint is a CJK ideograph or Kana/Hangul character allowing inter-character breaks.
/// 判定是否為 CJK 表意字元或假名/韓文字元 (允許字元間斷行)。
/// </summary>
/// <param name="cp">32-bit Unicode codepoint. / 32 位元 Unicode 碼點。</param>
/// <returns>True if CJK/Kana/Hangul, false otherwise. / 若符合則傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto IsCjkIdeograph(const std::uint32_t cp) noexcept -> bool {
    return (cp >= 0x4E00U && cp <= 0x9FFFU) ||
           (cp >= 0x3400U && cp <= 0x4DBFU) ||
           (cp >= 0x20000U && cp <= 0x2A6DFU) ||
           (cp >= 0x3040U && cp <= 0x30FFU) || // Japanese Kana / 日文假名
           (cp >= 0xAC00U && cp <= 0xD7AFU);   // Hangul syllables / 韓文音節
}

/// <summary>
/// Checks whether a codepoint is prohibited from appearing at the start of a line.
/// 判定是否為行首禁止標點符號 (不能出現在行首，如 ，。、？！）。
/// </summary>
/// <param name="cp">32-bit Unicode codepoint. / 32 位元 Unicode 碼點。</param>
/// <returns>True if line-start prohibited, false otherwise. / 若為行首禁止字元傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto IsLineStartProhibited(const std::uint32_t cp) noexcept -> bool {
    switch (cp) {
        case ',': case '.': case '!': case '?': case ':': case ';':
        case ')': case ']': case '}': case '>':
        case 0x3001U: // Ideographic comma / 、
        case 0x3002U: // Ideographic full stop / 。
        case 0xFF0CU: // Fullwidth comma / ，
        case 0xFF0EU: // Fullwidth full stop / ．
        case 0xFF01U: // Fullwidth exclamation mark / ！
        case 0xFF1FU: // Fullwidth question mark / ？
        case 0xFF1AU: // Fullwidth colon / ：
        case 0xFF1BU: // Fullwidth semicolon / ；
        case 0x300DU: // Right corner bracket / 」
        case 0x300FU: // Right white corner bracket / 』
        case 0x3011U: // Right black lenticular bracket / 】
        case 0xFF09U: // Fullwidth right parenthesis / ）
            return true;
        default:
            return false;
    }
}

/// <summary>
/// Checks whether a codepoint is prohibited from appearing at the end of a line.
/// 判定是否為行尾禁止標點符號 (不能出現在行尾，如（「『【)。
/// </summary>
/// <param name="cp">32-bit Unicode codepoint. / 32 位元 Unicode 碼點。</param>
/// <returns>True if line-end prohibited, false otherwise. / 若為行尾禁止字元傳回 true，否則傳回 false。</returns>
COMPAT_NODISCARD auto IsLineEndProhibited(const std::uint32_t cp) noexcept -> bool {
    switch (cp) {
        case '(': case '[': case '{': case '<':
        case 0x300CU: // Left corner bracket / 「
        case 0x300EU: // Left white corner bracket / 『
        case 0x3010U: // Left black lenticular bracket / 【
        case 0xFF08U: // Fullwidth left parenthesis / （
            return true;
        default:
            return false;
    }
}

/// <summary>
/// Pure helper computing the break opportunity before codepoint cp given previous codepoint prevCp.
/// 純函數輔助方法，依據前後碼點判定當前位置之斷行機會等級。
/// </summary>
/// <param name="prevCp">Previous Unicode codepoint. / 前一個 Unicode 碼點。</param>
/// <param name="cp">Current Unicode codepoint. / 當前 Unicode 碼點。</param>
/// <returns>BreakOpportunity classification. / 斷行機會等級。</returns>
COMPAT_NODISCARD auto ClassifyBreakOpportunity(
    const std::uint32_t prevCp,
    const std::uint32_t cp
) noexcept -> BreakOpportunity {
    if (cp == '\n') {
        return BreakOpportunity::MustBreak;
    }

    BreakOpportunity opp = BreakOpportunity::None;
    if (prevCp == '\n' || prevCp == ' ' || prevCp == '\t') {
        // Allow breaking after newline or whitespace / 換行或空格後方允許折行
        opp = BreakOpportunity::CanBreak;
    } else if (IsCjkIdeograph(prevCp) && IsCjkIdeograph(cp)) {
        // Allow breaking between two CJK characters / 兩個中文字元之間允許折行
        opp = BreakOpportunity::CanBreak;
    } else if (IsCjkIdeograph(prevCp) && !IsLineStartProhibited(cp)) {
        // Allow breaking after a CJK character unless next is line-start prohibited
        // 中文字元之後，且下一個字元非行首禁止標點
        opp = BreakOpportunity::CanBreak;
    } else if (IsCjkIdeograph(cp) && !IsLineEndProhibited(prevCp)) {
        // Allow breaking before a CJK character unless previous is line-end prohibited
        // 中文字元之前，且前一個字元非行尾禁止標點
        opp = BreakOpportunity::CanBreak;
    }

    // Kinsoku shori protection: enforce None before line-start prohibited or after line-end prohibited punctuation
    // 避頭尾禁則保護：若當前字元為行首禁止或前一字元為行尾禁止標點，強制為 None
    if (IsLineStartProhibited(cp) || IsLineEndProhibited(prevCp)) {
        return BreakOpportunity::None;
    }
    return opp;
}

} // anonymous namespace

/// <summary>
/// Private Pimpl implementation of LineBreaker.
/// LineBreaker 之私有 Pimpl 實作結構。
/// </summary>
struct LineBreaker::Impl {
    /// <summary>
    /// Scans UTF-8 text and emits all valid line break opportunities.
    /// 掃描 UTF-8 文字並產出所有合法的斷行機會點。
    /// </summary>
    /// <param name="text">UTF-8 input text view. / UTF-8 輸入文字視圖。</param>
    /// <returns>Vector of LineBreak points. / LineBreak 斷行點清單。</returns>
    COMPAT_NODISCARD auto FindBreaks(const compat::string_view text) const -> std::vector<LineBreak> {
        std::vector<LineBreak> breaks;
        if (text.empty()) {
            return breaks;
        }

        std::size_t pos = 0;
        std::uint32_t prevCp = 0;

        while (pos < text.size()) {
            std::size_t bytes = 0;
            const std::uint32_t cp = FallbackFontHelper::DecodeUtf8(
                text.data() + pos, text.size() - pos, bytes);
            if (bytes == 0) {
                break;
            }

            if (pos > 0) {
                const BreakOpportunity opp = ClassifyBreakOpportunity(prevCp, cp);
                breaks.push_back(LineBreak{ pos, opp });
            }

            prevCp = cp;
            pos += bytes;
        }

        // End of string is always a valid break point / 字串結尾必能斷行
        breaks.push_back(LineBreak{ text.size(), BreakOpportunity::CanBreak });
        return breaks;
    }
};

LineBreaker::LineBreaker() : m_impl(std::make_unique<Impl>()) {}

// Out-of-line destructor where Impl is a complete type
// 於此定義解構子，此時 Impl 為完整型別
LineBreaker::~LineBreaker() = default;

auto LineBreaker::FindBreaks(const compat::string_view text) const -> std::vector<LineBreak> {
    if (m_impl) {
        return m_impl->FindBreaks(text);
    }
    return {};
}

} // namespace text
} // namespace cppui
