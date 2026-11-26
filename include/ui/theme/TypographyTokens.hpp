// filepath: include/ui/theme/TypographyTokens.hpp
/**
 * @file TypographyTokens.hpp
 * @brief Declares default typographic hierarchy token constants and the TypographyTokens structure.
 *        宣告 CPPUI 主題系統之預設排版階層權杖常數與 TypographyTokens 結構。
 */

#pragma once

#include <string>
#include "compat/Compat.hpp"
#include "ui/text/Font.hpp"

namespace cppui {
namespace theme {

namespace DefaultTypographyTokens {
    // Font Family Defaults / 預設字型家族名稱
    COMPAT_INLINE_VAR constexpr const char* FontFamily = "Segoe UI";
    COMPAT_INLINE_VAR constexpr const char* FontFamilyMonospace = "Consolas";

    // Font Size Scale (pt / DIP) / 字級大小比例尺
    COMPAT_INLINE_VAR constexpr float FontSizeCaption = 11.0f;
    COMPAT_INLINE_VAR constexpr float FontSizeBody = 14.0f;
    COMPAT_INLINE_VAR constexpr float FontSizeSubtitle = 16.0f;
    COMPAT_INLINE_VAR constexpr float FontSizeTitle = 20.0f;
    COMPAT_INLINE_VAR constexpr float FontSizeHeader = 24.0f;

    // Font Weight Constants / 字重常數
    COMPAT_INLINE_VAR constexpr text::FontWeight FontWeightRegular = text::FontWeight::Regular;
    COMPAT_INLINE_VAR constexpr text::FontWeight FontWeightMedium = text::FontWeight::Medium;
    COMPAT_INLINE_VAR constexpr text::FontWeight FontWeightSemiBold = text::FontWeight::SemiBold;
    COMPAT_INLINE_VAR constexpr text::FontWeight FontWeightBold = text::FontWeight::Bold;
} // namespace DefaultTypographyTokens

/// <summary>
/// Centralized typography and font specification tokens structure (TypographyTokens).
/// 集中式排版與字型代幣結構 (TypographyTokens)，定義全域字型家族、等寬家族與階層式字級規範。
/// </summary>
struct TypographyTokens {
    // Primary UI font family name / 主要 UI 字型家族名稱
    std::string fontFamily = DefaultTypographyTokens::FontFamily;
    // Monospace font family name / 等寬字型家族名稱
    std::string fontFamilyMonospace = DefaultTypographyTokens::FontFamilyMonospace;

    // Font Size Scale (pt / DIP) / 字級大小比例尺
    float fontSizeCaption = DefaultTypographyTokens::FontSizeCaption;
    float fontSizeBody = DefaultTypographyTokens::FontSizeBody;
    float fontSizeSubtitle = DefaultTypographyTokens::FontSizeSubtitle;
    float fontSizeTitle = DefaultTypographyTokens::FontSizeTitle;
    float fontSizeHeader = DefaultTypographyTokens::FontSizeHeader;

    // Font Weight Constants / 字重常數
    text::FontWeight fontWeightRegular = DefaultTypographyTokens::FontWeightRegular;
    text::FontWeight fontWeightMedium = DefaultTypographyTokens::FontWeightMedium;
    text::FontWeight fontWeightSemiBold = DefaultTypographyTokens::FontWeightSemiBold;
    text::FontWeight fontWeightBold = DefaultTypographyTokens::FontWeightBold;
};

} // namespace theme
} // namespace cppui
