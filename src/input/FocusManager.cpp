// filepath: src/input/FocusManager.cpp
/**
 * @file FocusManager.cpp
 * @brief Implements global keyboard focus tracking, GotFocus/LostFocus dispatch, and Tab/Shift+Tab navigation.
 *        實作全域鍵盤焦點追蹤、GotFocus/LostFocus 事件派發與 Tab/Shift+Tab 鍵盤導航。
 */

#include "ui/input/FocusManager.hpp"
#include <cstddef>
#include <iterator>
#include "ui/input/FocusEventArgs.hpp"
#include "ui/input/EventRoute.hpp"
#include "ui/core/UIElement.hpp"

namespace cppui {
namespace input {

auto FocusManager::Get() noexcept -> FocusManager& {
    static FocusManager s_instance;
    return s_instance;
}

auto FocusManager::SetFocus(core::UIElement* const element) -> bool {
    if (element == m_focusedElement) {
        return true;
    }

    if (element && (!element->IsFocusable() || !element->IsVisible())) {
        return false;
    }

    core::UIElement* const oldFocus = m_focusedElement;
    m_focusedElement = element;

    // 1. Notify the previous element of focus loss (LostFocus)
    // 1. 通知舊焦點元件失焦 (LostFocus)
    if (oldFocus) {
        oldFocus->SetFocusedInternal(false);
        FocusEventArgs lostArgs(StandardEvents::LostFocus, oldFocus, oldFocus, element);
        EventRoute route(oldFocus);
        route.DispatchDirect(StandardEvents::LostFocus, lostArgs);
    }

    // 2. Notify the new element of focus acquisition (GotFocus)
    // 2. 通知新焦點元件獲焦 (GotFocus)
    if (element) {
        element->SetFocusedInternal(true);
        FocusEventArgs gotArgs(StandardEvents::GotFocus, element, oldFocus, element);
        EventRoute route(element);
        route.DispatchDirect(StandardEvents::GotFocus, gotArgs);
    }

    return true;
}

auto FocusManager::ClearFocus() -> void {
    SetFocus(nullptr);
}

auto FocusManager::NotifyElementDestroyed(core::UIElement* const element) noexcept -> void {
    if (m_focusedElement == element) {
        m_focusedElement = nullptr;
    }
}

auto FocusManager::CollectFocusableElements(
    core::UIElement* const current,
    std::vector<core::UIElement*>& outList
) -> void {
    if (!current || !current->IsVisible()) {
        return;
    }

    if (current->IsFocusable() && current->IsTabStop()) {
        outList.push_back(current);
    }

    const std::size_t childCount = current->GetVisualChildrenCount();
    for (const std::size_t i : compat::views::iota(std::size_t{ 0 }, childCount)) {
        core::Visual* const childVisual = current->GetVisualChild(i);
        if (auto* const childUI = dynamic_cast<core::UIElement*>(childVisual)) {
            CollectFocusableElements(childUI, outList);
        }
    }
}

auto FocusManager::MoveFocus(core::UIElement* const root, const bool forward) -> bool {
    if (!root) {
        return false;
    }

    std::vector<core::UIElement*> focusables;
    CollectFocusableElements(root, focusables);
    if (focusables.empty()) {
        return false;
    }

    // Stable-sort candidates in ascending TabIndex order
    // 依 TabIndex 升序穩定排序
    compat::ranges::stable_sort(
        focusables,
        [](const core::UIElement* const a, const core::UIElement* const b) noexcept -> bool {
            return a->GetTabIndex() < b->GetTabIndex();
        }
    );

    std::size_t targetIndex = 0;
    const auto it = compat::ranges::find(focusables, m_focusedElement);
    if (it == focusables.end()) {
        targetIndex = forward ? 0 : (focusables.size() - 1);
    } else {
        const std::size_t currentIdx = static_cast<std::size_t>(std::distance(focusables.begin(), it));
        if (forward) {
            targetIndex = (currentIdx + 1) % focusables.size();
        } else {
            targetIndex = (currentIdx == 0) ? (focusables.size() - 1) : (currentIdx - 1);
        }
    }

    return SetFocus(focusables[targetIndex]);
}

} // namespace input
} // namespace cppui
