// filepath: include/ui/text/BiDiAnalyzer.hpp
/**
 * @file BiDiAnalyzer.hpp
 * @brief Declares the Unicode Bidirectional Algorithm (UAX #9) analyzer
 *        for segmenting mixed LTR/RTL text runs and determining base direction.
 *        宣告 Unicode 雙向演算法 (UAX #9) 分析器，用於切分混合 LTR/RTL 文字區段並判定基礎書寫方向。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"

namespace cppui {
namespace text {

// Overall paragraph reading direction for bidirectional text.
// 雙向文字總體段落流向。
enum class BiDiDirection : std::uint8_t {
    LeftToRight = 0, // Left-to-right flow / 由左至右流向
    RightToLeft = 1, // Right-to-left flow / 由右至左流向
    Mixed       = 2  // Mixed bidirectional flow / 雙向混合流向
};

/// <summary>
/// Represents a single directional run produced by bidirectional text analysis.
/// 雙向文字分析產出之單一方向切片 (BiDi Run)。
/// </summary>
struct BiDiRun {
    std::size_t  startIndex     = 0;     // Starting byte/character index in the UTF-8 string / UTF-8 字串中的起始位元組索引
    std::size_t  length         = 0;     // Byte length of this run / 此切片之長度
    std::uint8_t embeddingLevel = 0;     // Unicode bidirectional embedding level (even=LTR, odd=RTL) / Unicode 雙向嵌入等級 (偶數為 LTR，奇數為 RTL)
    bool         isRtl          = false; // Whether this run flows right-to-left / 是否為由右至左書寫
};

/// <summary>
/// Unicode bidirectional text analyzer implementing UAX #9 segmentation.
/// Parses mixed Arabic/Hebrew (RTL) and Latin/CJK (LTR) text into directional runs.
/// Unicode 雙向文字分析器 (BiDiAnalyzer)。
/// 實作 Unicode UAX #9 演算法，解析混合阿拉伯文/希伯來文 (RTL) 與拉丁/東亞文字 (LTR) 之排版流向。
/// </summary>
class BiDiAnalyzer {
public:
    /// <summary>
    /// Constructs a bidirectional text analyzer instance.
    /// 建構雙向文字分析器實例。
    /// </summary>
    BiDiAnalyzer();

    /// <summary>
    /// Destroys the bidirectional text analyzer instance.
    /// 解構雙向文字分析器實例。
    /// </summary>
    ~BiDiAnalyzer();

    // Non-copyable / 禁止複製
    BiDiAnalyzer(const BiDiAnalyzer&) = delete;
    auto operator=(const BiDiAnalyzer&) -> BiDiAnalyzer& = delete;

    /// <summary>
    /// Analyzes a UTF-8 paragraph and segments it into directional BiDi runs.
    /// 分析 UTF-8 段落文本並切分出雙向文字切片列表。
    /// </summary>
    /// <param name="text">UTF-8 string view to analyze. / 待分析之 UTF-8 字串視圖。</param>
    /// <param name="defaultDir">Default paragraph direction (defaults to LeftToRight). / 預設段落流向，預設為 LeftToRight。</param>
    /// <returns>Vector of segmented BiDiRun items. / 已分割之 BiDiRun 切片清單。</returns>
    COMPAT_NODISCARD auto Analyze(
        compat::string_view text,
        BiDiDirection defaultDir = BiDiDirection::LeftToRight
    ) const -> std::vector<BiDiRun>;

    /// <summary>
    /// Detects the base text direction of a paragraph.
    /// 判定段落的基礎文本流向。
    /// </summary>
    /// <param name="text">Text view to inspect. / 待檢測之文字視圖。</param>
    /// <returns>Detected base direction (LeftToRight, RightToLeft, or Mixed). / 判定得出之基礎流向 (LeftToRight、RightToLeft 或 Mixed)。</returns>
    COMPAT_NODISCARD auto DetectBaseDirection(compat::string_view text) const -> BiDiDirection;

private:
    struct Impl; // Forward declaration for Pimpl / Pimpl 前置宣告
    compat::propagate_const<std::unique_ptr<Impl>> m_impl; // Deep const-propagating Pimpl / 深層常數傳播 Pimpl 指標
};

} // namespace text
} // namespace cppui
