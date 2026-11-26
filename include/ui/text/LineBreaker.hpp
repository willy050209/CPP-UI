// filepath: include/ui/text/LineBreaker.hpp
/**
 * @file LineBreaker.hpp
 * @brief Declares the LineBreaker engine implementing Unicode Standard Annex #14
 *        line breaking algorithm for soft wraps and mandatory line endings.
 *        宣告遵循 Unicode UAX #14 規範之換行分析器 (LineBreaker)，計算軟折行與強制換行點。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"

namespace cppui {
namespace text {

// Unicode line breaking opportunity classification (UAX #14).
// Unicode 換行斷詞機會等級 (UAX #14)。
enum class BreakOpportunity : std::uint8_t {
    None      = 0, // Breaking prohibited / 禁止斷行 (例如多字節 UTF-8 中間或特定標點前方)
    CanBreak  = 1, // Soft break allowed / 允許軟折行 (例如空格、中文字元邊界、連字號)
    MustBreak = 2  // Mandatory hard break / 強制硬換行 (例如 \n 或 \r\n)
};

/// <summary>
/// Represents a single line break candidate position and opportunity level.
/// 單一換行點資料結構。
/// </summary>
struct LineBreak {
    std::size_t      position    = 0;                      // Byte offset in the UTF-8 string / UTF-8 字串中之位元組位置
    BreakOpportunity opportunity = BreakOpportunity::None; // Break opportunity level / 斷行機會等級
};

/// <summary>
/// Unicode line break analyzer following UAX #14 rules to compute potential soft
/// and mandatory line break boundaries for paragraph text.
/// Unicode 換行分析器 (LineBreaker)，依據 Unicode UAX #14 規範計算段落文字的潛在軟換行與強制換行邊界。
/// </summary>
class LineBreaker {
public:
    /// <summary>
    /// Constructs a line break analyzer instance.
    /// 建構換行分析器實例。
    /// </summary>
    LineBreaker();

    /// <summary>
    /// Destroys the line break analyzer instance.
    /// 解構換行分析器實例。
    /// </summary>
    ~LineBreaker();

    // Non-copyable / 禁止複製
    LineBreaker(const LineBreaker&) = delete;
    auto operator=(const LineBreaker&) -> LineBreaker& = delete;

    /// <summary>
    /// Finds all line break opportunities within a UTF-8 string.
    /// 計算 UTF-8 字串中的所有斷行機會點。
    /// </summary>
    /// <param name="text">UTF-8 string view to analyze. / 待分析之 UTF-8 字串視圖。</param>
    /// <returns>Vector of valid break positions and opportunity levels. / 所有合法換行位置及機會等級之清單。</returns>
    COMPAT_NODISCARD auto FindBreaks(compat::string_view text) const -> std::vector<LineBreak>;

private:
    struct Impl; // Forward declaration for Pimpl / Pimpl 前置宣告
    compat::propagate_const<std::unique_ptr<Impl>> m_impl; // Deep const-propagating Pimpl / 深層常數傳播 Pimpl 指標
};

} // namespace text
} // namespace cppui
