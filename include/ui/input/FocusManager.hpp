// filepath: include/ui/input/FocusManager.hpp
/**
 * @file FocusManager.hpp
 * @brief Global focus management hub maintaining focus state, dispatching focus events, and executing Tab navigation.
 *        全域焦點管理中樞，維護焦點狀態、分發焦點事件與 Tab 導航。
 */

#pragma once

#include <vector>
#include "compat/Compat.hpp"
#include "ui/input/InputTypes.hpp"

namespace cppui {
namespace core {
    class UIElement;
} // namespace core

namespace input {

/// <summary>
/// Global focus management hub responsible for tracking the focused element,
/// dispatching GotFocus/LostFocus events, and performing Tab / Shift+Tab keyboard navigation.
/// 全域焦點管理中樞，負責維護當前焦點元件、處理 GotFocus / LostFocus 事件、並執行 Tab / Shift+Tab 鍵盤導航尋路演算法。
/// </summary>
class FocusManager {
public:
    /// <summary>
    /// Gets the singleton FocusManager instance reference.
    /// 取得焦點管理器單例引用。
    /// </summary>
    /// <returns>FocusManager instance reference. / FocusManager 實例引用。</returns>
    static auto Get() noexcept -> FocusManager&;

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    FocusManager() = default;

    /// <summary>
    /// Default destructor.
    /// 預設解構子。
    /// </summary>
    ~FocusManager() = default;

    // Non-copyable
    // 禁止拷貝
    FocusManager(const FocusManager&) = delete;
    auto operator=(const FocusManager&) -> FocusManager& = delete;

    /// <summary>
    /// Gets the currently focused UIElement pointer.
    /// 取得當前擁有焦點之 UI 元件指標。
    /// </summary>
    /// <returns>Focused UIElement pointer, or nullptr if none. / UIElement 指標，若無焦點則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetFocusedElement() const noexcept -> core::UIElement* { return m_focusedElement; }

    /// <summary>
    /// Moves keyboard focus to the specified element; passing nullptr clears focus.
    /// 切換鍵盤焦點至指定元件；傳入 nullptr 則清空焦點。
    /// </summary>
    /// <param name="element">Target UIElement pointer. / 目標 UI 元件指標。</param>
    /// <returns>True if focus transitioned successfully; otherwise false. / 若焦點成功切換傳回 true，否則傳回 false。</returns>
    auto SetFocus(core::UIElement* element) -> bool;

    /// <summary>
    /// Clears the current keyboard focus.
    /// 清除當前焦點。
    /// </summary>
    auto ClearFocus() -> void;

    /// <summary>
    /// Executes Tab keyboard navigation to move focus to the next or previous focusable element.
    /// 執行 Tab 鍵盤導航尋路切換焦點。
    /// </summary>
    /// <param name="root">Navigation root element. / 導航根節點。</param>
    /// <param name="forward">True for forward Tab; false for backward Shift+Tab. / true 為 Tab 順向；false 為 Shift+Tab 逆向。</param>
    /// <returns>True if focus moved to another element. / 若成功切換至下一個焦點元件傳回 true。</returns>
    auto MoveFocus(core::UIElement* root, bool forward = true) -> bool;

    /// <summary>
    /// Notifies the focus manager that an element is being destroyed to prevent dangling pointers.
    /// 元件解構通知，防止懸空指標。
    /// </summary>
    /// <param name="element">UIElement pointer being destroyed. / 即將解構之 UI 元件指標。</param>
    auto NotifyElementDestroyed(core::UIElement* element) noexcept -> void;

private:
    static auto CollectFocusableElements(core::UIElement* current, std::vector<core::UIElement*>& outList) -> void;

    core::UIElement* m_focusedElement = nullptr;
};

} // namespace input
} // namespace cppui
