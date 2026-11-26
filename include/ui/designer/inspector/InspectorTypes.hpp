// filepath: include/ui/designer/inspector/InspectorTypes.hpp
/**
 * @file InspectorTypes.hpp
 * @brief Core data types for the CPPUI Designer property and event inspector.
 *        CPPUI Designer 屬性與事件檢查器核心型別定義。
 */

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"

namespace cppui {
namespace designer {
namespace inspector {

/// <summary>
/// Inspector active tab mode enumeration.
/// 檢查器分頁模式列舉 (InspectorTab)。
/// </summary>
enum class InspectorTab : std::uint8_t {
    Properties = 0, // Property editing tab / 屬性編輯分頁
    Events     = 1  // Event and MVVM binding tab / 事件與 MVVM 綁定分頁
};

/// <summary>
/// Multi-selection property value consistency state.
/// 多選屬性數值狀態列舉 (MultiValueState)。
/// </summary>
enum class MultiValueState : std::uint8_t {
    SingleValue = 0, // Consistent single value / 單一一致數值
    Mixed       = 1, // Different values across selection / 多選時具有不同數值 (顯示 Mixed / 多重數值佔位符)
    Unset       = 2  // Unset or inherited default / 未設定或繼承預設值
};

/// <summary>
/// Property input validation result structure.
/// 屬性輸入驗證結果 (ValidationResult)。
/// </summary>
struct ValidationResult {
    // True if validation succeeded / 驗證是否通過
    bool isValid = true;
    // Error description when invalid / 驗證失敗時的錯誤訊息
    std::string errorMessage;

    /// <summary>
    /// Creates a successful validation result.
    /// 建立成功的驗證結果。
    /// </summary>
    /// <returns>Valid ValidationResult. / 驗證通過之結果。</returns>
    COMPAT_NODISCARD static auto Ok() noexcept -> ValidationResult {
        return { true, "" };
    }

    /// <summary>
    /// Creates a failed validation result with an error message.
    /// 建立失敗的驗證結果並附帶錯誤訊息。
    /// </summary>
    /// <param name="msg">Validation error message. / 錯誤訊息字串。</param>
    /// <returns>Invalid ValidationResult. / 驗證失敗之結果。</returns>
    COMPAT_NODISCARD static auto Error(std::string msg) noexcept -> ValidationResult {
        return { false, std::move(msg) };
    }
};

/// <summary>
/// Inspected property specification encapsulating metadata, current value, and multi-selection state.
/// 檢查器受檢屬性規格描述項 (InspectedProperty)，封裝單一屬性在檢查器介面上的顯示元資料、當前數值與多選狀態。
/// </summary>
struct CPPUI_API InspectedProperty {
    // Internal property identifier (e.g. "Width", "Canvas.Left") / 屬性內部識別名稱 (如 "Width", "Canvas.Left")
    std::string name;
    // Display label in inspector / 顯示名稱
    std::string displayName;
    // Grouping category / 分組目錄
    PropertyCategory category = PropertyCategory::Common;
    // Friendly type name (e.g. "double", "Thickness", "Color") / 數值型別名稱 (如 "double", "Thickness", "Color")
    std::string typeName;
    // Default property value / 預設值
    PropertyValue defaultValue;
    // Current effective property value / 當前生效數值
    PropertyValue currentValue;
    // Single or mixed multi-selection state / 單值或多重值狀態
    MultiValueState valueState = MultiValueState::SingleValue;
    // True if this is an attached property / 是否為附加屬性
    bool isAttached = false;
    // True if read-only in inspector / 是否為唯讀屬性
    bool isReadOnly = false;
    // Available enum option strings when applicable / 若為列舉型別時的可選字串清單
    std::vector<std::string> enumOptions;
    // Theme token suggestions (e.g. ColorTokens / MetricTokens) / 主題代幣建議清單
    std::vector<std::string> themeTokenSuggestions;

    /// <summary>
    /// Checks whether this property currently has mixed values across multiple selected nodes.
    /// 檢查此屬性是否處於多重數值 (Mixed) 狀態。
    /// </summary>
    /// <returns>True if valueState is Mixed. / 若為 Mixed 狀態則回傳 true。</returns>
    COMPAT_NODISCARD auto IsMixed() const noexcept -> bool {
        return valueState == MultiValueState::Mixed;
    }
};

/// <summary>
/// Event descriptor detailing a routed event or MVVM Command supported by a control.
/// 事件描述項 (EventDescriptor)，描述控制項所支援之路由事件或 MVVM Command 介面。
/// </summary>
struct CPPUI_API EventDescriptor {
    // Event name (e.g. "Click", "TextChanged") / 事件名稱 (例如 "Click", "TextChanged")
    std::string eventName;
    // Display name (e.g. "Click (點擊事件)") / 顯示名稱
    std::string displayName;
    // Category label (e.g. "Mouse", "Keyboard", "Action") / 分類名稱
    std::string eventCategory;
    // Delegate signature (e.g. "void(RoutedEventArgs&)") / 委派簽章
    std::string parameterSignature;
    // Default handler prefix (e.g. "OnClick") / 預設處理函式字首
    std::string defaultHandlerPrefix;
    // True if this entry represents an MVVM ICommand binding / 是否支援 MVVM ICommand 綁定
    bool isCommand = false;
};

/// <summary>
/// Event and MVVM command binding state for an inspected control.
/// 事件與 MVVM 綁定狀態 (EventBindingState)，呈現目前控制項在特定事件上的綁定現況。
/// </summary>
struct CPPUI_API EventBindingState {
    // Event metadata descriptor / 事件描述項
    EventDescriptor descriptor;
    // Currently bound handler name or ViewModel command path / 目前綁定的處理常式或 ViewModel 路徑
    std::string boundHandlerOrCommand;
    // True if a binding is configured / 是否已建立綁定
    bool isBound = false;
    // True for MVVM Command binding; false for code-behind event handler / 是否為 Command 綁定 (反之為程式碼後置事件處理常式)
    bool isMvvmCommand = false;
};

} // namespace inspector
} // namespace designer
} // namespace cppui
