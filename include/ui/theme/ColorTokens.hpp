// filepath: include/ui/theme/ColorTokens.hpp
/**
 * @file ColorTokens.hpp
 * @brief Declares default semantic color token constants and the mutable ColorTokens structure for CPPUI themes.
 *        宣告 CPPUI 主題系統之預設語意色彩權杖常數與可客製化 ColorTokens 結構。
 */

#pragma once

#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace theme {

namespace DefaultColorTokens {
    // --- Window & Surface / 視窗與表面 ---
    COMPAT_INLINE_VAR constexpr core::Color WindowBackground{ 24, 26, 32, 255 };
    COMPAT_INLINE_VAR constexpr core::Color SurfaceBackground{ 32, 36, 46, 255 };
    COMPAT_INLINE_VAR constexpr core::Color SurfaceBorder{ 50, 56, 70, 255 };
    COMPAT_INLINE_VAR constexpr core::Color CardBackground{ 40, 45, 58, 255 };

    // --- Interactive Controls (Button, TextBox, CheckBox) / 互動控制項狀態 ---
    COMPAT_INLINE_VAR constexpr core::Color ControlBackground{ 45, 52, 70, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlHoverBackground{ 60, 75, 105, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlPressedBackground{ 32, 40, 58, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlDisabledBackground{ 35, 38, 45, 255 };

    COMPAT_INLINE_VAR constexpr core::Color ControlBorder{ 70, 80, 100, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlHoverBorder{ 95, 110, 135, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlFocusedBorder{ 0, 160, 255, 255 };
    COMPAT_INLINE_VAR constexpr core::Color ControlDisabledBorder{ 50, 55, 65, 255 };

    // --- Accent & Brand / 品牌與強調節點 ---
    COMPAT_INLINE_VAR constexpr core::Color AccentPrimary{ 0, 122, 255, 255 };
    COMPAT_INLINE_VAR constexpr core::Color AccentHover{ 20, 140, 255, 255 };
    COMPAT_INLINE_VAR constexpr core::Color AccentPressed{ 0, 100, 220, 255 };
    COMPAT_INLINE_VAR constexpr core::Color AccentDisabled{ 0, 122, 255, 100 };
    COMPAT_INLINE_VAR constexpr core::Color AccentText{ 255, 255, 255, 255 };

    // --- Typography & Foregrounds / 文字與排版 ---
    COMPAT_INLINE_VAR constexpr core::Color TextPrimary{ 255, 255, 255, 255 };
    COMPAT_INLINE_VAR constexpr core::Color TextSecondary{ 160, 168, 184, 255 };
    COMPAT_INLINE_VAR constexpr core::Color TextDisabled{ 90, 96, 110, 255 };
    COMPAT_INLINE_VAR constexpr core::Color TextPlaceholder{ 120, 130, 150, 255 };
    COMPAT_INLINE_VAR constexpr core::Color TextOnAccent{ 255, 255, 255, 255 };

    // --- Semantic Feedback / 語意狀態色彩 ---
    COMPAT_INLINE_VAR constexpr core::Color Success{ 40, 167, 69, 255 };
    COMPAT_INLINE_VAR constexpr core::Color Warning{ 255, 193, 7, 255 };
    COMPAT_INLINE_VAR constexpr core::Color Error{ 220, 53, 69, 255 };
    COMPAT_INLINE_VAR constexpr core::Color Info{ 23, 162, 184, 255 };
} // namespace DefaultColorTokens

/// <summary>
/// Centralized semantic color tokens structure (ColorTokens) covering surfaces, controls, accents, typography, and semantic feedback.
/// 集中式語意色彩代幣結構 (ColorTokens)，涵蓋視窗、介面容器表面、互動控制項、品牌強調色、排版文字及語意狀態色彩。
/// </summary>
struct ColorTokens {
    // --- Window & Surface / 視窗與表面 ---
    core::Color windowBackground{ DefaultColorTokens::WindowBackground };
    core::Color surfaceBackground{ DefaultColorTokens::SurfaceBackground };
    core::Color surfaceBorder{ DefaultColorTokens::SurfaceBorder };
    core::Color cardBackground{ DefaultColorTokens::CardBackground };

    // --- Interactive Controls / 互動控制項狀態 (Button, TextBox, CheckBox) ---
    core::Color controlBackground{ DefaultColorTokens::ControlBackground };
    core::Color controlHoverBackground{ DefaultColorTokens::ControlHoverBackground };
    core::Color controlPressedBackground{ DefaultColorTokens::ControlPressedBackground };
    core::Color controlDisabledBackground{ DefaultColorTokens::ControlDisabledBackground };

    core::Color controlBorder{ DefaultColorTokens::ControlBorder };
    core::Color controlHoverBorder{ DefaultColorTokens::ControlHoverBorder };
    core::Color controlFocusedBorder{ DefaultColorTokens::ControlFocusedBorder };
    core::Color controlDisabledBorder{ DefaultColorTokens::ControlDisabledBorder };

    // --- Accent & Brand / 品牌與強調節點 ---
    core::Color accentPrimary{ DefaultColorTokens::AccentPrimary };
    core::Color accentHover{ DefaultColorTokens::AccentHover };
    core::Color accentPressed{ DefaultColorTokens::AccentPressed };
    core::Color accentDisabled{ DefaultColorTokens::AccentDisabled };
    core::Color accentText{ DefaultColorTokens::AccentText };

    // --- Typography & Foregrounds / 文字與排版 ---
    core::Color textPrimary{ DefaultColorTokens::TextPrimary };
    core::Color textSecondary{ DefaultColorTokens::TextSecondary };
    core::Color textDisabled{ DefaultColorTokens::TextDisabled };
    core::Color textPlaceholder{ DefaultColorTokens::TextPlaceholder };
    core::Color textOnAccent{ DefaultColorTokens::TextOnAccent };

    // --- Semantic Feedback / 語意狀態色彩 ---
    core::Color success{ DefaultColorTokens::Success };
    core::Color warning{ DefaultColorTokens::Warning };
    core::Color error{ DefaultColorTokens::Error };
    core::Color info{ DefaultColorTokens::Info };
};

} // namespace theme
} // namespace cppui
