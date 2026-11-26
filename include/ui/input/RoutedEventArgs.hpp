// filepath: include/ui/input/RoutedEventArgs.hpp
/**
 * @file RoutedEventArgs.hpp
 * @brief Base class for routed event arguments providing event metadata, source element, and handled flag.
 *        路由事件參數基底類別，提供路由事件參考、來源元件指標與中斷標記 (Handled)。
 */

#pragma once

#include "compat/Compat.hpp"
#include "ui/input/RoutedEvent.hpp"

namespace cppui {
namespace core {
    class UIElement;
} // namespace core

namespace input {

/// <summary>
/// Base class for routed event arguments (RoutedEventArgs).
/// 路由事件參數基底類別 (RoutedEventArgs)。
/// </summary>
class RoutedEventArgs {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    RoutedEventArgs() = default;

    /// <summary>
    /// Constructs event arguments with event metadata and optional source element.
    /// 建構具備事件元資料與來源元件之事件參數。
    /// </summary>
    /// <param name="routedEvent">Routed event descriptor reference. / 路由事件定義描述項常數引用。</param>
    /// <param name="source">Source UIElement pointer that raised the event. / 引發此事件之來源 UI 元件指標。</param>
    explicit RoutedEventArgs(const RoutedEvent& routedEvent, core::UIElement* source = nullptr) noexcept
        : m_routedEvent(&routedEvent), m_source(source), m_handled(false) {}

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    virtual ~RoutedEventArgs() = default;

    /// <summary>
    /// Gets the associated routed event metadata pointer.
    /// 取得關聯之路由事件元資料指標。
    /// </summary>
    /// <returns>RoutedEvent pointer. / RoutedEvent 指標。</returns>
    COMPAT_NODISCARD auto GetRoutedEvent() const noexcept -> const RoutedEvent* { return m_routedEvent; }

    /// <summary>
    /// Sets the associated routed event metadata.
    /// 設定關聯之路由事件元資料。
    /// </summary>
    /// <param name="routedEvent">RoutedEvent constant reference. / RoutedEvent 常數引用。</param>
    auto SetRoutedEvent(const RoutedEvent& routedEvent) noexcept -> void { m_routedEvent = &routedEvent; }

    /// <summary>
    /// Gets the source UIElement pointer that raised this event.
    /// 取得引發此事件之來源 UI 元件指標。
    /// </summary>
    /// <returns>Source UIElement pointer. / UIElement 來源指標。</returns>
    COMPAT_NODISCARD auto GetSource() const noexcept -> core::UIElement* { return m_source; }

    /// <summary>
    /// Sets the source UIElement pointer for this event.
    /// 設定引發此事件之來源 UI 元件指標。
    /// </summary>
    /// <param name="source">Source UIElement pointer. / UIElement 來源指標。</param>
    auto SetSource(core::UIElement* source) noexcept -> void { m_source = source; }

    /// <summary>
    /// Checks whether the event has been marked as handled.
    /// 檢查事件是否已被標記為已處理 (Handled)。
    /// </summary>
    /// <returns>True if handled; otherwise false. / 若已處理傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD auto IsHandled() const noexcept -> bool { return m_handled; }

    /// <summary>
    /// Sets the event handled status flag.
    /// 設定事件處理狀態標記。
    /// </summary>
    /// <param name="handled">Whether handled (defaults to true). / 是否已處理，預設為 true。</param>
    auto SetHandled(bool handled = true) noexcept -> void { m_handled = handled; }

protected:
    const RoutedEvent* m_routedEvent = nullptr;
    core::UIElement*   m_source = nullptr;
    bool               m_handled = false;
};

} // namespace input
} // namespace cppui
