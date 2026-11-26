// filepath: include/ui/designer/inspector/PropertyEditors.hpp
/**
 * @file PropertyEditors.hpp
 * @brief Specialized property editor model and defensive format validators for CPPUI Designer.
 *        專屬型別屬性編輯器模型與格式驗證器 (PropertyEditors)。
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"
#include "ui/designer/inspector/InspectorTypes.hpp"

namespace cppui {
namespace designer {
namespace inspector {

/// <summary>
/// Defensive property input format validation toolkit covering numbers, dimensions, Thickness, hex colors, and C++ identifiers.
/// 屬性輸入防禦性格式驗證工具集 (PropertyValidators)，提供針對數值、維度約束、Thickness 留白、色碼與識別字的格式驗證。
/// </summary>
class CPPUI_API PropertyValidators {
public:
    /// <summary>
    /// Validates floating-point format and numeric range, rejecting NaN, Inf, and trailing non-numeric characters.
    /// 驗證浮點數數值格式與範圍（嚴格防禦 NaN、Inf 及非數字字元）。
    /// </summary>
    /// <param name="text">Input text. / 輸入文字。</param>
    /// <param name="minVal">Minimum allowed value. / 允許最小值。</param>
    /// <param name="maxVal">Maximum allowed value. / 允許最大值。</param>
    /// <returns>ValidationResult with validity status and message. / 驗證結果與錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ValidateDouble(
        compat::string_view text,
        double minVal = -1e9,
        double maxVal = 1e9
    ) -> ValidationResult;

    /// <summary>
    /// Validates signed 64-bit integer format and range.
    /// 驗證整數數值格式與範圍。
    /// </summary>
    /// <param name="text">Input text. / 輸入文字。</param>
    /// <param name="minVal">Minimum allowed value. / 允許最小值。</param>
    /// <param name="maxVal">Maximum allowed value. / 允許最大值。</param>
    /// <returns>ValidationResult with validity status and message. / 驗證結果與錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ValidateInteger(
        compat::string_view text,
        std::int64_t minVal = -2147483648LL,
        std::int64_t maxVal = 2147483647LL
    ) -> ValidationResult;

    /// <summary>
    /// Validates layout dimensions (Width/Height), disallowing negative values and non-finite numbers.
    /// 驗證尺寸維度 (Width/Height)，強制不得為負數且不得為 NaN/Inf。
    /// </summary>
    /// <param name="text">Input text. / 輸入文字。</param>
    /// <returns>ValidationResult. / 驗證結果。</returns>
    COMPAT_NODISCARD static auto ValidateDimension(compat::string_view text) -> ValidationResult;

    /// <summary>
    /// Validates Thickness margin/padding strings (supports "5", "5, 10", "5, 10, 5, 10").
    /// 驗證 Thickness 外距留白字串（支援 "5", "5, 10", "5, 10, 5, 10"）。
    /// </summary>
    /// <param name="text">Input text. / 輸入文字。</param>
    /// <returns>ValidationResult. / 驗證結果。</returns>
    COMPAT_NODISCARD static auto ValidateThickness(compat::string_view text) -> ValidationResult;

    /// <summary>
    /// Validates hexadecimal color strings (e.g. "#FF0000", "#80FF0000", "#FFF").
    /// 驗證十六進位色彩字串（如 "#FF0000", "#80FF0000", "#FFF"）。
    /// </summary>
    /// <param name="text">Input text. / 輸入文字。</param>
    /// <returns>ValidationResult. / 驗證結果。</returns>
    COMPAT_NODISCARD static auto ValidateColorHex(compat::string_view text) -> ValidationResult;

    /// <summary>
    /// Validates a C++ identifier for event handler names and widget names.
    /// 驗證 C++ 識別字（用於事件處理常式名稱與節點名稱）。
    /// </summary>
    /// <param name="name">Identifier to validate. / 欲驗證之識別字。</param>
    /// <returns>ValidationResult. / 驗證結果。</returns>
    COMPAT_NODISCARD static auto ValidateIdentifier(compat::string_view name) -> ValidationResult;
};

/// <summary>
/// Specialized property editor model supporting single/mixed display formatting and defensive bidirectional parsing.
/// 專屬型別屬性編輯器模型 (PropertyEditorModel)，封裝單選/多選 Mixed 數值呈現、字串雙向序列化解析與防禦性型別轉換。
/// </summary>
class CPPUI_API PropertyEditorModel {
public:
    /// <summary>
    /// Formats a PropertyValue into an Inspector display string (returns "<Multiple Values>" when mixed).
    /// 格式化屬性值為 Inspector 顯示字串（若為 Mixed 則顯示 "<Multiple Values>"）。
    /// </summary>
    /// <param name="value">Current property value. / 當前屬性值。</param>
    /// <param name="isMixed">Whether the property is in Mixed multi-value state. / 是否處於多重數值狀態。</param>
    /// <returns>Formatted display string. / 顯示字串。</returns>
    COMPAT_NODISCARD static auto FormatDisplayString(
        const PropertyValue& value,
        bool isMixed = false
    ) -> std::string;

    /// <summary>
    /// Parses a text string into a boolean PropertyValue.
    /// 解析文字字串為布林 PropertyValue。
    /// </summary>
    /// <param name="text">Input boolean text. / 輸入布林字串。</param>
    /// <returns>Parsed PropertyValue or error string. / 解析後之 PropertyValue 或錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ParseBool(
        compat::string_view text
    ) -> compat::expected<PropertyValue, std::string>;

    /// <summary>
    /// Parses a text string into a floating-point or integer PropertyValue.
    /// 解析文字字串為浮點數或整數 PropertyValue。
    /// </summary>
    /// <param name="text">Input numeric text. / 輸入數值字串。</param>
    /// <param name="isInteger">True to parse as int32_t; false for double. / 是否解析為整數型別。</param>
    /// <returns>Parsed PropertyValue or error string. / 解析後之 PropertyValue 或錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ParseNumber(
        compat::string_view text,
        bool isInteger = false
    ) -> compat::expected<PropertyValue, std::string>;

    /// <summary>
    /// Parses a Thickness string ("5", "5, 10", "5, 10, 5, 10") into a PropertyValue.
    /// 解析 Thickness 字串（支援 "5", "5, 10", "5, 10, 5, 10"）為 PropertyValue。
    /// </summary>
    /// <param name="text">Input thickness text. / 輸入留白字串。</param>
    /// <returns>Parsed PropertyValue or error string. / 解析後之 PropertyValue 或錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ParseThickness(
        compat::string_view text
    ) -> compat::expected<PropertyValue, std::string>;

    /// <summary>
    /// Parses a hexadecimal color string into a Color PropertyValue.
    /// 解析十六進位色彩字串為 Color PropertyValue。
    /// </summary>
    /// <param name="hex">Input hex color string. / 輸入十六進位色彩字串。</param>
    /// <returns>Parsed PropertyValue or error string. / 解析後之 PropertyValue 或錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ParseColor(
        compat::string_view hex
    ) -> compat::expected<PropertyValue, std::string>;

    /// <summary>
    /// Parses an enum string into the typed PropertyValue corresponding to propName.
    /// 解析列舉字串為對應型別之 PropertyValue。
    /// </summary>
    /// <param name="propName">Target property name. / 目標屬性名稱。</param>
    /// <param name="text">Enum option text. / 列舉選項文字。</param>
    /// <returns>Parsed PropertyValue or error string. / 解析後之 PropertyValue 或錯誤訊息。</returns>
    COMPAT_NODISCARD static auto ParseEnum(
        compat::string_view propName,
        compat::string_view text
    ) -> compat::expected<PropertyValue, std::string>;

    /// <summary>
    /// Constructs a PropertyValue referencing a theme token.
    /// 建立參照主題代幣的 PropertyValue。
    /// </summary>
    /// <param name="tokenType">Theme token category type. / 主題代幣類型。</param>
    /// <param name="tokenName">Token identifier name. / 主題代幣識別名稱。</param>
    /// <returns>PropertyValue holding ThemeTokenRef. / 包含 ThemeTokenRef 的 PropertyValue。</returns>
    COMPAT_NODISCARD static auto CreateThemeTokenValue(
        ThemeTokenType tokenType,
        compat::string_view tokenName
    ) -> PropertyValue;
};

} // namespace inspector
} // namespace designer
} // namespace cppui
