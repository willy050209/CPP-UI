// filepath: include/ui/controls/ContextMenu.hpp
/**
 * @file ContextMenu.hpp
 * @brief Declares ContextMenu popup control and ContextMenuService for attaching right-click menus to UI elements.
 *        宣告右鍵上下文選單控制項 (ContextMenu) 與附屬服務管理器 (ContextMenuService)。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/MenuItem.hpp"
#include "ui/controls/Popup.hpp"

namespace cppui {
namespace layout {
class StackPanel;
} // namespace layout

namespace controls {

/// <summary>
/// Right-click context menu control (ContextMenu) inheriting from Popup,
/// hosting a vertical list of MenuItems with smart boundary flipping and light-dismiss.
/// 右鍵上下文選單控制項 (ContextMenu)，繼承自 Popup，承載直向排列之 MenuItem 清單，支援智慧翻轉與外部點擊關閉。
/// </summary>
class ContextMenu : public Popup {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ContextMenu();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ContextMenu() override = default;

    /// <summary>
    /// Appends a menu item to the context menu.
    /// 新增選單項目。
    /// </summary>
    /// <param name="item">MenuItem shared pointer; must not be nullptr. / MenuItem 智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when item is nullptr. / 當 item 為 nullptr 時擲出。</exception>
    auto AddMenuItem(std::shared_ptr<MenuItem> item) -> void;

    /// <summary>
    /// Removes a specific menu item from the context menu.
    /// 移除指定選單項目。
    /// </summary>
    /// <param name="item">MenuItem shared pointer to remove. / 待移除之 MenuItem 智慧指標。</param>
    auto RemoveMenuItem(const std::shared_ptr<MenuItem>& item) -> void;

    /// <summary>
    /// Removes all menu items from the context menu.
    /// 清空所有選單項目。
    /// </summary>
    auto ClearMenuItems() -> void;

    /// <summary>
    /// Gets the total number of menu items.
    /// 取得選單項目總數。
    /// </summary>
    /// <returns>Number of menu items. / 項目數量。</returns>
    COMPAT_NODISCARD auto GetMenuItemCount() const noexcept -> std::size_t;

    /// <summary>
    /// Retrieves a menu item by index.
    /// 依索引取得選單項目。
    /// </summary>
    /// <param name="index">Zero-based item index. / 項目索引。</param>
    /// <returns>MenuItem shared pointer, or nullptr if out of range. / MenuItem 智慧指標，若越界傳回 nullptr。</returns>
    COMPAT_NODISCARD auto GetMenuItem(std::size_t index) const -> std::shared_ptr<MenuItem>;

    /// <summary>
    /// Displays the context menu at the specified coordinates relative to the target element.
    /// 於指定目標元件之指定相對座標處彈出上下文選單。
    /// </summary>
    /// <param name="target">Anchor target UIElement pointer. / 錨定目標 UI 元件指標。</param>
    /// <param name="relativePos">Popup coordinates relative to the target element. / 相對於目標元件之彈出座標點。</param>
    auto Show(core::UIElement* target, core::Point relativePos) -> void;

    /// <summary>
    /// Closes the context menu.
    /// 關閉上下文選單。
    /// </summary>
    auto Close() -> void;

private:
    // Vertical panel hosting menu items / 承載選單項目之垂直排列面板
    std::shared_ptr<layout::StackPanel> m_panel;
    // Owned list of menu items / 持有之選單項目清單
    std::vector<std::shared_ptr<MenuItem>> m_items;
};

/// <summary>
/// Context menu attachment service (ContextMenuService) binding right-click popup invocation to any UIElement.
/// 上下文選單附屬服務管理器 (ContextMenuService)，為任意 UIElement 提供右鍵點擊自動彈出 ContextMenu 之綁定。
/// </summary>
class ContextMenuService {
public:
    /// <summary>
    /// Associates a ContextMenu with the specified element.
    /// 設定元件之右鍵上下文選單。
    /// </summary>
    /// <param name="element">Target UIElement pointer; must not be nullptr. / 目標 UI 元件指標，不可為 nullptr。</param>
    /// <param name="menu">ContextMenu shared pointer (nullptr clears the binding). / ContextMenu 智慧指標 (nullptr 表示清除綁定)。</param>
    /// <exception cref="std::invalid_argument">Thrown when element is nullptr. / 當 element 為 nullptr 時擲出。</exception>
    static auto SetContextMenu(core::UIElement* element, std::shared_ptr<ContextMenu> menu) -> void;

    /// <summary>
    /// Retrieves the ContextMenu associated with the specified element.
    /// 取得元件之右鍵上下文選單。
    /// </summary>
    /// <param name="element">Target UIElement pointer. / 目標 UI 元件指標。</param>
    /// <returns>ContextMenu shared pointer, or nullptr if none. / ContextMenu 智慧指標，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD static auto GetContextMenu(core::UIElement* element) -> std::shared_ptr<ContextMenu>;
};

} // namespace controls
} // namespace cppui
