// filepath: include/ui/text/Font.hpp
/**
 * @file Font.hpp
 * @brief Defines font weight, style, stretch, font metrics (FontMetrics), and font descriptors (FontDescriptor).
 *        定義字型粗細、樣式、伸展度、字型度量 (FontMetrics) 與字型描述規格 (FontDescriptor)。
 */

#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include "compat/Compat.hpp"

namespace cppui {
namespace text {

// Font weight levels aligned with OpenType and CSS specifications.
// 字型粗細等級 (對齊 OpenType 與 CSS 規格)。
enum class FontWeight : std::uint16_t {
    Thin       = 100, // Thin weight / 極細體
    ExtraLight = 200, // Extra-light weight / 特細體
    Light      = 300, // Light weight / 細體
    SemiLight  = 350, // Semi-light weight / 半細體
    Normal     = 400, // Normal weight / 標準體
    Regular    = 400, // Regular weight alias / 常規體別名
    Medium     = 500, // Medium weight / 中等體
    SemiBold   = 600, // Semi-bold weight / 半粗體
    Bold       = 700, // Bold weight / 粗體
    ExtraBold  = 800, // Extra-bold weight / 特粗體
    Black      = 900, // Black weight / 黑體
    ExtraBlack = 950  // Extra-black weight / 特黑體
};

// Font slant style.
// 字型樣式傾斜度。
enum class FontStyle : std::uint8_t {
    Normal  = 0, // Upright style / 正常直立
    Oblique = 1, // Mechanically slanted style / 傾斜體
    Italic  = 2  // True italic style / 斜體
};

// Horizontal font stretch level.
// 字型橫向寬度伸展等級。
enum class FontStretch : std::uint8_t {
    Undefined      = 0, // Unspecified stretch / 未定義
    UltraCondensed = 1, // Ultra-condensed width / 極窄
    ExtraCondensed = 2, // Extra-condensed width / 特窄
    Condensed      = 3, // Condensed width / 窄體
    SemiCondensed  = 4, // Semi-condensed width / 半窄
    Normal         = 5, // Normal width / 標準寬度
    Medium         = 5, // Medium width alias / 中等寬度別名
    SemiExpanded   = 6, // Semi-expanded width / 半寬
    Expanded       = 7, // Expanded width / 寬體
    ExtraExpanded  = 8, // Extra-expanded width / 特寬
    UltraExpanded  = 9  // Ultra-expanded width / 極寬
};

/// <summary>
/// Font measurement metrics expressed in DIP / floating-point units.
/// 字型度量測量數據 (以 DIP / 浮點數表示)。
/// </summary>
struct FontMetrics {
    float ascent             = 0.0f; // Height above baseline (typically positive) / 基線以上的高度 (通常為正值)
    float descent            = 0.0f; // Height below baseline (typically positive) / 基線以下的高度 (通常為正值)
    float lineGap            = 0.0f; // Recommended inter-line gap / 行間距
    float capHeight          = 0.0f; // Height of uppercase letters / 大寫字母頂部高度
    float xHeight            = 0.0f; // Height of lowercase 'x' / 小寫 x 頂部高度
    float underlinePosition  = 0.0f; // Vertical offset of underline relative to baseline / 底線相對於基線之垂直偏移
    float underlineThickness = 1.0f; // Stroke thickness of underline / 底線筆刷粗細

    /// <summary>
    /// Computes total single-line height (ascent + descent + lineGap).
    /// 計算單行總高度 (ascent + descent + lineGap)。
    /// </summary>
    /// <returns>Line height value. / 行高數值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetLineHeight() const noexcept -> float {
        return ascent + descent + lineGap;
    }

    /// <summary>
    /// Computes the ceiling-normalized pixel line height (std::ceil(ascent + descent + lineGap)).
    /// 計算並傳回標準化之整數像素行高 (std::ceil(ascent + descent + lineGap))。
    /// </summary>
    /// <returns>Ceiled pixel line height. / 上取整之像素行高數值。</returns>
    COMPAT_NODISCARD auto GetNormalizedLineHeight() const noexcept -> float {
        return std::ceil(ascent + descent + lineGap);
    }
};

/// <summary>
/// Font specification descriptor encapsulating family, size, weight, style, and stretch.
/// 字型描述規格 (FontDescriptor)，封裝家族名稱、字級、粗細、樣式與伸展度。
/// </summary>
class FontDescriptor {
public:
    /// <summary>
    /// Default constructor creating a Segoe UI 14pt font descriptor.
    /// 預設建構子，建立 Segoe UI 14pt 字型描述項。
    /// </summary>
    FontDescriptor()
        : m_family("Segoe UI")
        , m_size(14.0f)
        , m_weight(FontWeight::Normal)
        , m_style(FontStyle::Normal)
        , m_stretch(FontStretch::Normal) {}

    /// <summary>
    /// Constructs a complete font descriptor.
    /// 建構完整的字型描述項。
    /// </summary>
    /// <param name="family">Font family name view. / 字型家族名稱視圖。</param>
    /// <param name="size">Font size in DIPs. / 字型大小。</param>
    /// <param name="weight">Font weight (defaults to Normal). / 字型粗細，預設為 Normal。</param>
    /// <param name="style">Font style (defaults to Normal). / 字型樣式，預設為 Normal。</param>
    /// <param name="stretch">Horizontal stretch (defaults to Normal). / 橫向寬度伸展，預設為 Normal。</param>
    FontDescriptor(
        compat::string_view family,
        float size,
        FontWeight weight = FontWeight::Normal,
        FontStyle style = FontStyle::Normal,
        FontStretch stretch = FontStretch::Normal
    )
        : m_family(family.data(), family.size())
        , m_size(size)
        , m_weight(weight)
        , m_style(style)
        , m_stretch(stretch) {}

    /// <summary>
    /// Gets the font family name.
    /// 取得字型家族名稱。
    /// </summary>
    /// <returns>Font family string view. / 字型家族字串視圖。</returns>
    COMPAT_NODISCARD auto GetFamily() const noexcept -> compat::string_view {
        return compat::string_view(m_family.data(), m_family.size());
    }

    /// <summary>
    /// Gets the font size.
    /// 取得字型大小。
    /// </summary>
    /// <returns>Font size in DIPs/pixels. / 字型大小像素值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetSize() const noexcept -> float {
        return m_size;
    }

    /// <summary>
    /// Gets the font weight.
    /// 取得字型粗細。
    /// </summary>
    /// <returns>FontWeight enumeration value. / FontWeight 列舉值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetWeight() const noexcept -> FontWeight {
        return m_weight;
    }

    /// <summary>
    /// Gets the font style.
    /// 取得字型樣式。
    /// </summary>
    /// <returns>FontStyle enumeration value. / FontStyle 列舉值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetStyle() const noexcept -> FontStyle {
        return m_style;
    }

    /// <summary>
    /// Gets the font stretch.
    /// 取得字型寬度伸展度。
    /// </summary>
    /// <returns>FontStretch enumeration value. / FontStretch 列舉值。</returns>
    COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto GetStretch() const noexcept -> FontStretch {
        return m_stretch;
    }

    /// <summary>
    /// Sets the font size.
    /// 設定字型大小。
    /// </summary>
    /// <param name="size">Font size in DIPs/pixels. / 字型大小像素值。</param>
    auto SetSize(float size) noexcept -> void { m_size = size; }

    /// <summary>
    /// Sets the font family name.
    /// 設定字型家族名稱。
    /// </summary>
    /// <param name="family">Font family name view. / 字型家族名稱視圖。</param>
    auto SetFamily(compat::string_view family) -> void { m_family.assign(family.data(), family.size()); }

    /// <summary>
    /// Sets the font weight.
    /// 設定字型粗細。
    /// </summary>
    /// <param name="weight">FontWeight value. / FontWeight 列舉值。</param>
    auto SetWeight(FontWeight weight) noexcept -> void { m_weight = weight; }

    /// <summary>
    /// Sets the font style.
    /// 設定字型樣式。
    /// </summary>
    /// <param name="style">FontStyle value. / FontStyle 列舉值。</param>
    auto SetStyle(FontStyle style) noexcept -> void { m_style = style; }

    /// <summary>
    /// Sets the font stretch.
    /// 設定字型伸展度。
    /// </summary>
    /// <param name="stretch">FontStretch value. / FontStretch 列舉值。</param>
    auto SetStretch(FontStretch stretch) noexcept -> void { m_stretch = stretch; }

    /// <summary>
    /// Returns a copy of this descriptor with a new font size.
    /// 複製並產生指定大小之新字型描述項。
    /// </summary>
    /// <param name="size">New font size. / 新字型大小。</param>
    /// <returns>New FontDescriptor copy. / 新 FontDescriptor 副本。</returns>
    auto WithSize(float size) const -> FontDescriptor {
        FontDescriptor copy = *this;
        copy.m_size = size;
        return copy;
    }

    /// <summary>
    /// Returns a copy of this descriptor with a new font weight.
    /// 複製並產生指定粗細之新字型描述項。
    /// </summary>
    /// <param name="weight">New font weight. / 新字型粗細。</param>
    /// <returns>New FontDescriptor copy. / 新 FontDescriptor 副本。</returns>
    auto WithWeight(FontWeight weight) const -> FontDescriptor {
        FontDescriptor copy = *this;
        copy.m_weight = weight;
        return copy;
    }

    /// <summary>
    /// Returns a copy of this descriptor with a new font style.
    /// 複製並產生指定樣式之新字型描述項。
    /// </summary>
    /// <param name="style">New font style. / 新字型樣式。</param>
    /// <returns>New FontDescriptor copy. / 新 FontDescriptor 副本。</returns>
    auto WithStyle(FontStyle style) const -> FontDescriptor {
        FontDescriptor copy = *this;
        copy.m_style = style;
        return copy;
    }

    /// <summary>
    /// Checks equality with another font descriptor.
    /// 相等比較運算子。
    /// </summary>
    /// <param name="other">Other font descriptor to compare. / 另一個字型描述項。</param>
    /// <returns>True if all properties match. / 若所有屬性相同傳回 true。</returns>
    COMPAT_NODISCARD auto operator==(const FontDescriptor& other) const noexcept -> bool {
        return m_size == other.m_size &&
               m_weight == other.m_weight &&
               m_style == other.m_style &&
               m_stretch == other.m_stretch &&
               m_family == other.m_family;
    }

    /// <summary>
    /// Checks inequality with another font descriptor.
    /// 不相等比較運算子。
    /// </summary>
    /// <param name="other">Other font descriptor to compare. / 另一個字型描述項。</param>
    /// <returns>True if any property differs. / 若有任何屬性相異傳回 true。</returns>
    COMPAT_NODISCARD auto operator!=(const FontDescriptor& other) const noexcept -> bool {
        return !(*this == other);
    }

private:
    std::string m_family;                       // Font family name / 字型家族名稱
    float       m_size    = 14.0f;              // Font size in DIPs / 字型大小
    FontWeight  m_weight  = FontWeight::Normal; // Font weight / 字型粗細
    FontStyle   m_style   = FontStyle::Normal;  // Font style / 字型樣式
    FontStretch m_stretch = FontStretch::Normal;// Font stretch / 字型伸展度
};

// Convenience type alias for FontDescriptor.
// 字型規格類別別名 (Font -> FontDescriptor)。
using Font = FontDescriptor;

} // namespace text
} // namespace cppui
