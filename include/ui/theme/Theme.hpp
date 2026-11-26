// filepath: include/ui/theme/Theme.hpp
/**
 * @file Theme.hpp
 * @brief Declares the Theme class encapsulating Color, Typography, and Metric design tokens.
 *        宣告封裝色彩、字級排版與幾何度量設計權杖之 Theme 主題類別。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ThemeTypes.hpp"
#include "ColorTokens.hpp"
#include "TypographyTokens.hpp"
#include "MetricTokens.hpp"

namespace cppui {
namespace theme {

/// <summary>
/// Centralized design system and theme entity class (Theme) supporting Dark, Light, HighContrast presets and fluent customization.
/// 集中式設計規範與主題實體類別 (Theme)，封裝全域色彩、字級排版與幾何尺寸代幣，支援原廠暗色/亮色/高對比主題與鏈式客製設定。
/// </summary>
class Theme {
public:
    /// <summary>
    /// Creates a default Dark theme instance.
    /// 建立預設暗色主題實例 (Dark Theme)。
    /// </summary>
    /// <returns>Theme instance configured for dark mode. / 設定為暗色模式的 Theme 實例。</returns>
    COMPAT_NODISCARD static auto Dark() -> Theme;

    /// <summary>
    /// Creates a default Light theme instance.
    /// 建立預設亮色主題實例 (Light Theme)。
    /// </summary>
    /// <returns>Theme instance configured for light mode. / 設定為亮色模式的 Theme 實例。</returns>
    COMPAT_NODISCARD static auto Light() -> Theme;

    /// <summary>
    /// Creates an accessibility-focused High Contrast theme instance.
    /// 建立高對比輔助主題實例 (High Contrast Theme)。
    /// </summary>
    /// <returns>Theme instance configured for high contrast mode. / 設定為高對比模式的 Theme 實例。</returns>
    COMPAT_NODISCARD static auto HighContrast() -> Theme;

    /// <summary>
    /// Default constructs a Theme initialized with Dark mode tokens.
    /// 預設建構子 (預設為暗色主題)。
    /// </summary>
    Theme();

    /// <summary>
    /// Gets the active theme operation mode.
    /// 取得主題運作模式。
    /// </summary>
    /// <returns>ThemeMode enumeration value. / ThemeMode 列舉值。</returns>
    COMPAT_NODISCARD auto GetMode() const noexcept -> ThemeMode { return m_mode; }

    /// <summary>
    /// Sets the theme operation mode.
    /// 設定主題運作模式。
    /// </summary>
    /// <param name="mode">ThemeMode enumeration value. / ThemeMode 列舉值。</param>
    auto SetMode(ThemeMode mode) noexcept -> void { m_mode = mode; }

    /// <summary>
    /// Gets a const reference to the color tokens.
    /// 取得色彩代幣常數引用。
    /// </summary>
    /// <returns>Const reference to ColorTokens. / ColorTokens 常數引用。</returns>
    COMPAT_NODISCARD auto Colors() const noexcept -> const ColorTokens& { return m_colors; }

    /// <summary>
    /// Gets a mutable reference to the color tokens.
    /// 取得可修改之色彩代幣引用。
    /// </summary>
    /// <returns>Mutable reference to ColorTokens. / 可修改之 ColorTokens 引用。</returns>
    COMPAT_NODISCARD auto Colors() noexcept -> ColorTokens& { return m_colors; }

    /// <summary>
    /// Gets a const reference to the typography tokens.
    /// 取得排版代幣常數引用。
    /// </summary>
    /// <returns>Const reference to TypographyTokens. / TypographyTokens 常數引用。</returns>
    COMPAT_NODISCARD auto Typography() const noexcept -> const TypographyTokens& { return m_typography; }

    /// <summary>
    /// Gets a mutable reference to the typography tokens.
    /// 取得可修改之排版代幣引用。
    /// </summary>
    /// <returns>Mutable reference to TypographyTokens. / 可修改之 TypographyTokens 引用。</returns>
    COMPAT_NODISCARD auto Typography() noexcept -> TypographyTokens& { return m_typography; }

    /// <summary>
    /// Gets a const reference to the metric tokens.
    /// 取得幾何度量代幣常數引用。
    /// </summary>
    /// <returns>Const reference to MetricTokens. / MetricTokens 常數引用。</returns>
    COMPAT_NODISCARD auto Metrics() const noexcept -> const MetricTokens& { return m_metrics; }

    /// <summary>
    /// Gets a mutable reference to the metric tokens.
    /// 取得可修改之幾何度量代幣引用。
    /// </summary>
    /// <returns>Mutable reference to MetricTokens. / 可修改之 MetricTokens 引用。</returns>
    COMPAT_NODISCARD auto Metrics() noexcept -> MetricTokens& { return m_metrics; }

    // --- Fluent Configuration Methods / 鏈式配置方法 ---

    /// <summary>
    /// Overrides primary, hover, and pressed brand accent colors.
    /// 覆寫主要品牌突顯色彩。
    /// </summary>
    /// <param name="primary">Primary accent color. / 主要強調色。</param>
    /// <param name="hover">Hover state accent color. / 懸停強調色。</param>
    /// <param name="pressed">Pressed state accent color. / 按下強調色。</param>
    /// <returns>Reference to this Theme for fluent chaining. / 自身引用支援鏈式調用。</returns>
    auto WithAccent(core::Color primary, core::Color hover, core::Color pressed) -> Theme&;

    /// <summary>
    /// Overrides the global default UI font family name.
    /// 覆寫全域預設 UI 字型家族名稱。
    /// </summary>
    /// <param name="family">Non-empty font family name view. / 字型家族名稱視圖，不可為空。</param>
    /// <returns>Reference to this Theme for fluent chaining. / 自身引用支援鏈式調用。</returns>
    /// <exception cref="std::invalid_argument">Thrown when family is empty. / 當 family 為空時擲出。</exception>
    auto WithFontFamily(compat::string_view family) -> Theme&;

    /// <summary>
    /// Overrides the medium corner radius and scales small and large radii proportionally.
    /// 覆寫中型圓角半徑規格，並依比例調整小型與大型圓角半徑。
    /// </summary>
    /// <param name="mediumRadius">Medium corner radius in pixels. / 中型圓角像素半徑。</param>
    /// <returns>Reference to this Theme for fluent chaining. / 自身引用支援鏈式調用。</returns>
    auto WithCornerRadius(float mediumRadius) -> Theme&;

private:
    // Active theme mode / 當前主題運作模式
    ThemeMode        m_mode = ThemeMode::Dark;
    // Semantic color palette / 語意色彩調色盤
    ColorTokens      m_colors;
    // Typographic hierarchy / 排版字級階層
    TypographyTokens m_typography;
    // Geometric metrics / 幾何尺寸與間距度量
    MetricTokens     m_metrics;
};

} // namespace theme
} // namespace cppui
