// filepath: include/ui/input/EventRoute.hpp
/**
 * @file EventRoute.hpp
 * @brief Visual tree event routing path and bidirectional dispatcher (Tunnel / Direct / Bubble).
 *        樹狀事件路由路徑與雙向派發器 (Tunnel / Direct / Bubble)。
 */

#pragma once

#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/RoutedEventArgs.hpp"

namespace cppui {
namespace core {
    class UIElement;
} // namespace core

namespace input {

/// <summary>
/// Visual tree event routing path and bidirectional event dispatcher.
/// 樹狀事件路由路徑與雙向分發器。
/// </summary>
class EventRoute {
public:
    /// <summary>
    /// Routing node pairing a UIElement pointer with its LifetimeToken to prevent Use-After-Free during dispatch callbacks.
    /// 路由節點結構，結合 UIElement 指標與其 LifetimeToken，防範派發回呼中刪除物件引發 Use-After-Free。
    /// </summary>
    struct RouteNode {
        core::UIElement*    element = nullptr;
        core::LifetimeToken token;
    };

    /// <summary>
    /// Constructs an event route by traversing upward from the target node to the visual root.
    /// 建構事件路由路徑，自目標節點向上回溯構建路由鏈分支。
    /// </summary>
    /// <param name="target">Hit target UIElement pointer. / 命中之目標 UI 元件指標。</param>
    explicit EventRoute(core::UIElement* target);

    /// <summary>
    /// Gets the event target UIElement pointer.
    /// 取得事件目標元件指標。
    /// </summary>
    /// <returns>Target UIElement pointer. / UIElement 指標。</returns>
    COMPAT_NODISCARD auto GetTarget() const noexcept -> core::UIElement* { return m_target; }

    /// <summary>
    /// Gets the visual tree branch nodes from target up to root.
    /// 取得向上回溯至根節點之視覺樹分支節點清單。
    /// </summary>
    /// <returns>Constant reference to RouteNode vector. / RouteNode 清單引用。</returns>
    COMPAT_NODISCARD auto GetBranch() const noexcept -> const std::vector<RouteNode>& { return m_branch; }

    /// <summary>
    /// Executes the full Tunnel -> Bubble dispatch lifecycle in order.
    /// 依序執行完整的 Tunnel -> Direct/Bubble 派發週期。
    /// </summary>
    /// <param name="tunnelEvent">Tunneling event descriptor. / 隧道事件描述項。</param>
    /// <param name="bubbleEvent">Bubbling event descriptor. / 冒泡事件描述項。</param>
    /// <param name="args">Event arguments reference. / 事件參數引用。</param>
    auto Dispatch(
        const RoutedEvent& tunnelEvent,
        const RoutedEvent& bubbleEvent,
        RoutedEventArgs& args
    ) -> void;

    /// <summary>
    /// Executes a single direct event dispatch (Direct: target node only).
    /// 執行單一直接事件派發 (Direct: 僅派發至目標節點)。
    /// </summary>
    /// <param name="directEvent">Direct event descriptor. / 直接事件描述項。</param>
    /// <param name="args">Event arguments reference. / 事件參數引用。</param>
    auto DispatchDirect(const RoutedEvent& directEvent, RoutedEventArgs& args) -> void;

    /// <summary>
    /// Executes bubbling phase dispatch only (Bubble: Target -> Root).
    /// 僅執行冒泡階段派發 (Bubble: Target -> Root)。
    /// </summary>
    /// <param name="bubbleEvent">Bubbling event descriptor. / 冒泡事件描述項。</param>
    /// <param name="args">Event arguments reference. / 事件參數引用。</param>
    auto DispatchBubble(const RoutedEvent& bubbleEvent, RoutedEventArgs& args) -> void;

    /// <summary>
    /// Executes tunneling phase dispatch only (Tunnel: Root -> Target).
    /// 僅執行隧道階段派發 (Tunnel: Root -> Target)。
    /// </summary>
    /// <param name="tunnelEvent">Tunneling event descriptor. / 隧道事件描述項。</param>
    /// <param name="args">Event arguments reference. / 事件參數引用。</param>
    auto DispatchTunnel(const RoutedEvent& tunnelEvent, RoutedEventArgs& args) -> void;

private:
    core::UIElement*       m_target = nullptr;
    // Branch ordered from target to root: [target, parent1, parent2, ..., root]
    // 自目標至根節點排序之分支：[target, parent1, parent2, ..., root]
    std::vector<RouteNode> m_branch;
};

} // namespace input
} // namespace cppui
