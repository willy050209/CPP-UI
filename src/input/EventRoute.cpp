// filepath: src/input/EventRoute.cpp
/**
 * @file EventRoute.cpp
 * @brief Implements visual tree event routing path construction and Tunnel/Direct/Bubble dispatch with LifetimeToken UAF protection.
 *        實作樹狀事件路由路徑建構與雙向派發 (Tunnel/Direct/Bubble)，並以 LifetimeToken 防範 Use-After-Free。
 */

#include "ui/input/EventRoute.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace input {

namespace {

// Tail-recursive helper building the branch from target element up to root.
// 尾遞迴輔助函式：自目標元件向上回溯構建至根節點之路由分支。
auto buildBranchTail(
    core::UIElement* const current,
    std::vector<EventRoute::RouteNode>& branch
) -> void {
    if (!current) {
        return;
    }
    branch.push_back({ current, current->GetLifetimeToken() });
    buildBranchTail(current->GetParentUIElement(), branch);
}

} // anonymous namespace

EventRoute::EventRoute(core::UIElement* const target) : m_target(target) {
    buildBranchTail(target, m_branch);
}

auto EventRoute::Dispatch(
    const RoutedEvent& tunnelEvent,
    const RoutedEvent& bubbleEvent,
    RoutedEventArgs& args
) -> void {
    if (m_branch.empty()) {
        return;
    }

    args.SetSource(m_target);

    // 1. Tunneling phase (Root -> Target) using reverse view
    // 1. 隧道階段 (Tunneling: Root -> Target)，採用反向視圖走訪
    args.SetRoutedEvent(tunnelEvent);
    for (const auto& node : m_branch | compat::views::reverse) {
        if (node.token.IsAlive() && node.element) {
            node.element->RaiseEventInternal(tunnelEvent, args);
            if (args.IsHandled()) {
                return;
            }
        }
    }

    // 2. Bubbling phase (Target -> Root); tunnel phase returns immediately when handled
    // 2. 冒泡階段 (Bubbling: Target -> Root)；隧道階段若已處理即提早返回
    args.SetRoutedEvent(bubbleEvent);
    for (const auto& node : m_branch) {
        if (node.token.IsAlive() && node.element) {
            node.element->RaiseEventInternal(bubbleEvent, args);
        }
    }
}

auto EventRoute::DispatchDirect(const RoutedEvent& directEvent, RoutedEventArgs& args) -> void {
    if (!m_target) {
        return;
    }
    if (m_branch.empty() || (m_branch.front().token.IsAlive() && m_branch.front().element == m_target)) {
        args.SetSource(m_target);
        args.SetRoutedEvent(directEvent);
        m_target->RaiseEventInternal(directEvent, args);
    }
}

auto EventRoute::DispatchBubble(const RoutedEvent& bubbleEvent, RoutedEventArgs& args) -> void {
    if (m_branch.empty()) {
        return;
    }
    args.SetSource(m_target);
    args.SetRoutedEvent(bubbleEvent);
    for (const auto& node : m_branch) {
        if (node.token.IsAlive() && node.element) {
            node.element->RaiseEventInternal(bubbleEvent, args);
        }
    }
}

auto EventRoute::DispatchTunnel(const RoutedEvent& tunnelEvent, RoutedEventArgs& args) -> void {
    if (m_branch.empty()) {
        return;
    }
    args.SetSource(m_target);
    args.SetRoutedEvent(tunnelEvent);
    for (const auto& node : m_branch | compat::views::reverse) {
        if (node.token.IsAlive() && node.element) {
            node.element->RaiseEventInternal(tunnelEvent, args);
        }
    }
}

} // namespace input
} // namespace cppui
