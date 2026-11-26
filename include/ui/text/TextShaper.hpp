// filepath: include/ui/text/TextShaper.hpp
/**
 * @file TextShaper.hpp
 * @brief Declares the TextShaper and ShapedRun classes for OpenType glyph shaping,
 *        metric calculations, advances, and cluster mapping.
 *        宣告跨平台字形塑形器 (TextShaper) 與切片類別 (ShapedRun)，負責 OpenType 字符塑形、度量與群集映射。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/text/Font.hpp"

namespace cppui {
namespace text {

/// <summary>
/// Information for a single shaped OpenType glyph.
/// 單一塑形字形資訊 (Shaped Glyph)。
/// </summary>
struct ShapedGlyph {
    std::uint16_t glyphId      = 0;    // OpenType glyph identifier / OpenType 字形識別碼
    std::uint32_t clusterIndex = 0;    // Starting cluster index in source UTF-8/UTF-16 text / 原 UTF-8/UTF-16 字串群集起始索引
    float         xAdvance     = 0.0f; // Horizontal advance width / 橫向推進寬度
    float         yAdvance     = 0.0f; // Vertical advance height / 縱向推進高度
    float         xOffset      = 0.0f; // Horizontal visual offset / 橫向視覺偏移
    float         yOffset      = 0.0f; // Vertical visual offset / 縱向視覺偏移
};

/// <summary>
/// Contiguous run of shaped glyphs sharing a single font and writing direction.
/// 連續塑形字符切片 (Shaped Run)，封裝單一字型與單一書寫方向下的連續字形度量與排版數據。
/// </summary>
class ShapedRun {
public:
    /// <summary>
    /// Default constructor creating an empty ShapedRun.
    /// 預設建構空白的 ShapedRun。
    /// </summary>
    ShapedRun() = default;

    /// <summary>
    /// Constructs a ShapedRun with font, direction, total width, and shaped glyphs.
    /// 建構帶有字型、流向與字形清單的 ShapedRun。
    /// </summary>
    /// <param name="font">Font descriptor used for shaping. / 使用的字型描述符。</param>
    /// <param name="isRtl">Whether the run flows right-to-left. / 是否為由右至左書寫。</param>
    /// <param name="totalWidth">Total advance width of the run. / 總排版推進寬度。</param>
    /// <param name="glyphs">Shaped glyph array. / 已塑形字形陣列。</param>
    ShapedRun(
        const FontDescriptor& font,
        bool isRtl,
        float totalWidth,
        std::vector<ShapedGlyph> glyphs
    )
        : m_font(font)
        , m_isRtl(isRtl)
        , m_totalWidth(totalWidth)
        , m_glyphs(std::move(glyphs)) {}

    /// <summary>
    /// Gets the font descriptor associated with this shaped run.
    /// 取得塑形切片所屬之字型描述符。
    /// </summary>
    /// <returns>Const reference to the font descriptor. / 字型描述符引用。</returns>
    COMPAT_NODISCARD auto GetFont() const noexcept -> const FontDescriptor& {
        return m_font;
    }

    /// <summary>
    /// Checks whether this run flows right-to-left.
    /// 檢查是否為由右至左書寫。
    /// </summary>
    /// <returns>True if RTL, false otherwise. / 若為 RTL 傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto IsRtl() const noexcept -> bool {
        return m_isRtl;
    }

    /// <summary>
    /// Gets the total horizontal advance width of this run.
    /// 取得此切片在排版上的總橫向寬度。
    /// </summary>
    /// <returns>Total advance width. / 總推進寬度。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetTotalWidth() const noexcept -> float {
        return m_totalWidth;
    }

    /// <summary>
    /// Gets a read-only span view of the shaped glyphs.
    /// 取得塑形字形陣列之唯讀 span 視圖。
    /// </summary>
    /// <returns>Read-only span of ShapedGlyph. / ShapedGlyph 唯讀 span。</returns>
    COMPAT_NODISCARD auto GetGlyphs() const noexcept -> compat::span<const ShapedGlyph> {
        return compat::span<const ShapedGlyph>(m_glyphs.data(), m_glyphs.size());
    }

    /// <summary>
    /// Gets the total number of glyphs in this run.
    /// 取得包含之字形總數。
    /// </summary>
    /// <returns>Glyph count. / 字形數量。</returns>
    COMPAT_NODISCARD auto GetGlyphCount() const noexcept -> std::size_t {
        return m_glyphs.size();
    }

private:
    FontDescriptor           m_font;              // Font descriptor / 字型描述符
    bool                     m_isRtl      = false;// Right-to-left flag / 由右至左標記
    float                    m_totalWidth = 0.0f; // Total advance width / 總推進寬度
    std::vector<ShapedGlyph> m_glyphs;            // Shaped glyphs / 塑形字形列表
};

/// <summary>
/// Cross-platform glyph shaper invoking DirectWrite / HarfBuzz / CoreText or fallback
/// shaping to compute glyph mappings and geometric advances.
/// 跨平台字形塑形器 (TextShaper)，負責調用平台底層或備援管線進行字符映射與幾何度量計算。
/// </summary>
class TextShaper {
public:
    /// <summary>
    /// Constructs a text shaper instance.
    /// 建構字形塑形器實例。
    /// </summary>
    TextShaper();

    /// <summary>
    /// Destroys the text shaper instance.
    /// 解構字形塑形器實例。
    /// </summary>
    ~TextShaper();

    // Non-copyable / 禁止複製
    TextShaper(const TextShaper&) = delete;
    auto operator=(const TextShaper&) -> TextShaper& = delete;

    /// <summary>
    /// Shapes a UTF-8 string into a list of ShapedRun objects with geometric metrics.
    /// 將 UTF-8 字串塑形為帶有幾何度量的 ShapedRun 列表。
    /// </summary>
    /// <param name="text">UTF-8 text view to shape. / 待塑形之文字字串視圖。</param>
    /// <param name="font">Font descriptor used for shaping. / 排版所採用的字型描述符。</param>
    /// <returns>Vector of shaped runs. / 塑形完成之 ShapedRun 向量清單。</returns>
    COMPAT_NODISCARD auto Shape(
        compat::string_view text,
        const FontDescriptor& font
    ) const -> std::vector<ShapedRun>;

private:
    struct Impl; // Forward declaration for Pimpl / Pimpl 前置宣告
    compat::propagate_const<std::unique_ptr<Impl>> m_impl; // Deep const-propagating Pimpl / 深層常數傳播 Pimpl 指標
};

} // namespace text
} // namespace cppui
