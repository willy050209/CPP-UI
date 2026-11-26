// filepath: src/theme/Theme.cpp
/**
 * @file Theme.cpp
 * @brief Implements the default Dark, Light, and HighContrast theme factories and fluent customization methods.
 *        實作預設 Dark、Light 與 HighContrast 主題工廠及鏈式客製化配置方法。
 */

#include "ui/theme/Theme.hpp"
#include <stdexcept>

namespace cppui {
namespace theme {

Theme::Theme() : m_mode(ThemeMode::Dark) {
    // Default construction initializes Dark theme tokens via ColorTokens defaults
    // 預設建構即透過 ColorTokens 預設值採用 Dark 主題代幣
}

auto Theme::Dark() -> Theme {
    Theme theme;
    theme.m_mode = ThemeMode::Dark;
    // Apply default dark token palette explicitly / 明確套用預設暗色調色盤代幣
    theme.m_colors = ColorTokens{};
    return theme;
}

auto Theme::Light() -> Theme {
    Theme theme;
    theme.m_mode = ThemeMode::Light;

    // Light surfaces and windows (soft off-white tones to reduce glare)
    // 亮色表面與視窗（柔和淺灰色調，避免過度亮白刺眼）
    theme.m_colors.windowBackground  = core::Color(234, 236, 240, 255);
    theme.m_colors.surfaceBackground = core::Color(242, 244, 248, 255);
    theme.m_colors.surfaceBorder     = core::Color(214, 219, 228, 255);
    theme.m_colors.cardBackground    = core::Color(248, 249, 250, 255);

    // Control state colors / 控制項狀態色彩
    theme.m_colors.controlBackground          = core::Color(228, 232, 240, 255);
    theme.m_colors.controlHoverBackground     = core::Color(218, 224, 234, 255);
    theme.m_colors.controlPressedBackground   = core::Color(206, 213, 224, 255);
    theme.m_colors.controlDisabledBackground  = core::Color(232, 235, 239, 255);
    theme.m_colors.controlBorder              = core::Color(190, 198, 212, 255);
    theme.m_colors.controlHoverBorder         = core::Color(155, 166, 188, 255);
    theme.m_colors.controlFocusedBorder       = core::Color(0, 120, 215, 255);
    theme.m_colors.controlDisabledBorder      = core::Color(210, 215, 222, 255);

    // Brand and accent colors / 品牌與突顯色彩
    theme.m_colors.accentPrimary  = core::Color(0, 120, 215, 255);
    theme.m_colors.accentHover    = core::Color(16, 110, 190, 255);
    theme.m_colors.accentPressed  = core::Color(0, 90, 158, 255);
    theme.m_colors.accentDisabled = core::Color(0, 120, 215, 100);
    theme.m_colors.accentText     = core::Color(255, 255, 255, 255);

    // Typography and foreground colors / 排版與文字色彩
    theme.m_colors.textPrimary     = core::Color(25, 30, 40, 255);
    theme.m_colors.textSecondary   = core::Color(90, 100, 115, 255);
    theme.m_colors.textDisabled    = core::Color(150, 156, 168, 255);
    theme.m_colors.textPlaceholder = core::Color(140, 150, 165, 255);
    theme.m_colors.textOnAccent    = core::Color(255, 255, 255, 255);

    return theme;
}

auto Theme::HighContrast() -> Theme {
    Theme theme;
    theme.m_mode = ThemeMode::HighContrast;

    // High-contrast pure black background, crisp white text, and vivid borders
    // 高對比黑底白字與明豔強烈邊界
    theme.m_colors.windowBackground  = core::Color(0, 0, 0, 255);
    theme.m_colors.surfaceBackground = core::Color(0, 0, 0, 255);
    theme.m_colors.surfaceBorder     = core::Color(255, 255, 255, 255);
    theme.m_colors.cardBackground    = core::Color(0, 0, 0, 255);

    theme.m_colors.controlBackground          = core::Color(0, 0, 0, 255);
    theme.m_colors.controlHoverBackground     = core::Color(30, 30, 30, 255);
    theme.m_colors.controlPressedBackground   = core::Color(60, 60, 60, 255);
    theme.m_colors.controlDisabledBackground  = core::Color(20, 20, 20, 255);
    theme.m_colors.controlBorder              = core::Color(255, 255, 255, 255);
    theme.m_colors.controlHoverBorder         = core::Color(0, 255, 255, 255);
    theme.m_colors.controlFocusedBorder       = core::Color(255, 255, 0, 255);
    theme.m_colors.controlDisabledBorder      = core::Color(128, 128, 128, 255);

    theme.m_colors.accentPrimary  = core::Color(0, 255, 255, 255);
    theme.m_colors.accentHover    = core::Color(128, 255, 255, 255);
    theme.m_colors.accentPressed  = core::Color(0, 200, 200, 255);
    theme.m_colors.accentDisabled = core::Color(0, 128, 128, 255);
    theme.m_colors.accentText     = core::Color(0, 0, 0, 255);

    theme.m_colors.textPrimary     = core::Color(255, 255, 255, 255);
    theme.m_colors.textSecondary   = core::Color(200, 200, 200, 255);
    theme.m_colors.textDisabled    = core::Color(128, 128, 128, 255);
    theme.m_colors.textPlaceholder = core::Color(160, 160, 160, 255);
    theme.m_colors.textOnAccent    = core::Color(0, 0, 0, 255);

    return theme;
}

auto Theme::WithAccent(
    const core::Color primary,
    const core::Color hover,
    const core::Color pressed
) -> Theme& {
    m_colors.accentPrimary = primary;
    m_colors.accentHover   = hover;
    m_colors.accentPressed = pressed;
    return *this;
}

auto Theme::WithFontFamily(const compat::string_view family) -> Theme& {
    // Fail-fast check for empty font family name / 提早驗證字型家族名稱不可為空
    if (family.empty()) {
        throw std::invalid_argument("Theme::WithFontFamily: family name cannot be empty.");
    }
    m_typography.fontFamily = std::string(family.data(), family.size());
    return *this;
}

auto Theme::WithCornerRadius(const float mediumRadius) -> Theme& {
    // Scale small and large radii proportionally from mediumRadius
    // 依據 mediumRadius 等比例計算小型與大型圓角半徑
    m_metrics.cornerRadiusMedium = mediumRadius;
    m_metrics.cornerRadiusSmall  = mediumRadius * 0.5f;
    m_metrics.cornerRadiusLarge  = mediumRadius * 1.5f;
    return *this;
}

} // namespace theme
} // namespace cppui
