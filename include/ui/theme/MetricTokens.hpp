// filepath: include/ui/theme/MetricTokens.hpp
/**
 * @file MetricTokens.hpp
 * @brief Declares default geometric, padding, and corner radius token constants and the MetricTokens structure.
 *        宣告 CPPUI 主題系統之預設幾何間距、內距與圓角權杖常數與 MetricTokens 結構。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"

namespace cppui {
namespace theme {

namespace DefaultMetricTokens {
    // Corner Radii / 圓角尺度
    COMPAT_INLINE_VAR constexpr float CornerRadiusSmall = 3.0f;
    COMPAT_INLINE_VAR constexpr float CornerRadiusMedium = 6.0f;
    COMPAT_INLINE_VAR constexpr float CornerRadiusLarge = 8.0f;
    COMPAT_INLINE_VAR constexpr float CornerRadiusPill = 999.0f;

    // Border Thickness / 邊框粗細
    COMPAT_INLINE_VAR constexpr float BorderThicknessDefault = 1.0f;
    COMPAT_INLINE_VAR constexpr float BorderThicknessFocused = 2.0f;

    // Common Control Paddings / 控制項常用內距
    COMPAT_INLINE_VAR constexpr core::Thickness PaddingButton{ 16.0f, 8.0f, 16.0f, 8.0f };
    COMPAT_INLINE_VAR constexpr core::Thickness PaddingInput{ 10.0f, 6.0f, 10.0f, 6.0f };

    // Spacing Scale / 排版間距階層
    COMPAT_INLINE_VAR constexpr float SpacingXs = 4.0f;
    COMPAT_INLINE_VAR constexpr float SpacingSm = 8.0f;
    COMPAT_INLINE_VAR constexpr float SpacingMd = 16.0f;
    COMPAT_INLINE_VAR constexpr float SpacingLg = 24.0f;
    COMPAT_INLINE_VAR constexpr float SpacingXl = 32.0f;
} // namespace DefaultMetricTokens

/// <summary>
/// Centralized geometric spacing and corner radius tokens structure (MetricTokens).
/// 集中式幾何間距與圓角代幣結構 (MetricTokens)，提供統一的邊框粗細、圓角半徑、控制項內距與排版間距尺度。
/// </summary>
struct MetricTokens {
    // Corner Radii / 圓角尺度
    float cornerRadiusSmall = DefaultMetricTokens::CornerRadiusSmall;
    float cornerRadiusMedium = DefaultMetricTokens::CornerRadiusMedium;
    float cornerRadiusLarge = DefaultMetricTokens::CornerRadiusLarge;
    float cornerRadiusPill = DefaultMetricTokens::CornerRadiusPill;

    // Border Thickness / 邊框粗細
    float borderThicknessDefault = DefaultMetricTokens::BorderThicknessDefault;
    float borderThicknessFocused = DefaultMetricTokens::BorderThicknessFocused;

    // Common Control Paddings / 控制項常用內距
    core::Thickness paddingButton{ DefaultMetricTokens::PaddingButton };
    core::Thickness paddingInput{ DefaultMetricTokens::PaddingInput };

    // Spacing Scale / 排版間距階層
    float spacingXs = DefaultMetricTokens::SpacingXs;
    float spacingSm = DefaultMetricTokens::SpacingSm;
    float spacingMd = DefaultMetricTokens::SpacingMd;
    float spacingLg = DefaultMetricTokens::SpacingLg;
    float spacingXl = DefaultMetricTokens::SpacingXl;
};

} // namespace theme
} // namespace cppui
