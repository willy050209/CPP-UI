// filepath: include/ui/controls/ToolTipService.hpp
/**
 * @file ToolTipService.hpp
 * @brief Declares ToolTipService for attaching tooltip behavior and automatic hover display to UI elements.
 *        宣告懸停提示服務管理器 (ToolTipService)，為 UI 元件提供附屬 ToolTip 設定與自動彈出隱藏機制。
 */

#pragma once

#include <memory>
#include "compat/Compat.hpp"
#include "ui/controls/ToolTip.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// Tooltip attachment service (ToolTipService) managing attached ToolTips and hover show/hide behavior for any UIElement.
/// 懸停提示服務管理器 (ToolTipService)，為任意 UIElement 提供附屬 ToolTip 設定與自動彈出隱藏。
/// </summary>
class ToolTipService {
public:
    /// <summary>
    /// Attaches a plain-text tooltip to the specified element.
    /// 為指定元素設定純文字提示。
    /// </summary>
    /// <param name="element">Target UIElement pointer; must not be nullptr. / 目標 UI 元件指標，不可為 nullptr。</param>
    /// <param name="text">Tooltip text view. / 提示字串視圖。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    static auto SetToolTip(core::UIElement* element, compat::string_view text) -> void;

    /// <summary>
    /// Attaches a custom ToolTip control to the specified element.
    /// 為指定元素設定自訂 ToolTip 元件。
    /// </summary>
    /// <param name="element">Target UIElement pointer; must not be nullptr. / 目標 UI 元件指標，不可為 nullptr。</param>
    /// <param name="toolTip">ToolTip shared pointer (nullptr clears the tooltip). / ToolTip 智慧指標 (nullptr 表示清除提示)。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    static auto SetToolTip(core::UIElement* element, std::shared_ptr<ToolTip> toolTip) -> void;

    /// <summary>
    /// Retrieves the ToolTip associated with the specified element.
    /// 取得指定元素關聯之 ToolTip。
    /// </summary>
    /// <param name="element">Target UIElement pointer. / 目標 UI 元件指標。</param>
    /// <returns>Associated ToolTip shared pointer, or nullptr if none. / ToolTip 智慧指標，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD static auto GetToolTip(core::UIElement* element) -> std::shared_ptr<ToolTip>;

    /// <summary>
    /// Immediately shows the tooltip popup associated with the specified element.
    /// 立即開啟指定元素關聯之提示浮層。
    /// </summary>
    /// <param name="element">Target UIElement pointer. / 目標 UI 元件指標。</param>
    static auto ShowToolTip(core::UIElement* element) -> void;

    /// <summary>
    /// Immediately hides the tooltip popup associated with the specified element.
    /// 立即隱藏指定元素關聯之提示浮層。
    /// </summary>
    /// <param name="element">Target UIElement pointer. / 目標 UI 元件指標。</param>
    static auto HideToolTip(core::UIElement* element) -> void;
};

} // namespace controls
} // namespace cppui
