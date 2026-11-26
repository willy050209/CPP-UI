// filepath: include/ui/input/FocusEventArgs.hpp
/**
 * @file FocusEventArgs.hpp
 * @brief Routed event arguments for keyboard focus transitions (GotFocus / LostFocus).
 *        鍵盤焦點切換 (GotFocus / LostFocus) 路由事件參數定義。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/input/RoutedEventArgs.hpp"

namespace cppui {
namespace input {

/// <summary>
/// Event arguments for keyboard focus changes (FocusEventArgs).
/// 焦點變更事件參數 (FocusEventArgs)。
/// </summary>
class FocusEventArgs : public RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    FocusEventArgs() = default;

    /// <summary>
    /// Constructs focus change event arguments.
    /// 建構焦點變更事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer. / 引發事件之來源 UI 元件指標。</param>
    /// <param name="oldFocus">Previous element that lost focus. / 失去焦點之原 UI 元件指標。</param>
    /// <param name="newFocus">New element that gained focus. / 獲得焦點之新 UI 元件指標。</param>
    FocusEventArgs(
        const RoutedEvent& routedEvent,
        core::UIElement* source,
        core::UIElement* oldFocus,
        core::UIElement* newFocus
    ) noexcept
        : RoutedEventArgs(routedEvent, source)
        , m_oldFocus(oldFocus)
        , m_newFocus(newFocus) {}

    /// <summary>
    /// Gets the previous element that lost focus.
    /// 取得失去焦點之原元件指標。
    /// </summary>
    /// <returns>UIElement pointer, or nullptr if none. / UIElement 指標，若原本無焦點則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetOldFocus() const noexcept -> core::UIElement* { return m_oldFocus; }

    /// <summary>
    /// Gets the new element that gained focus.
    /// 取得獲得焦點之新元件指標。
    /// </summary>
    /// <returns>UIElement pointer, or nullptr if none. / UIElement 指標，若無新焦點則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetNewFocus() const noexcept -> core::UIElement* { return m_newFocus; }

private:
    core::UIElement* m_oldFocus = nullptr;
    core::UIElement* m_newFocus = nullptr;
};

} // namespace input
} // namespace cppui
