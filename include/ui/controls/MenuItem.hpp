// filepath: include/ui/controls/MenuItem.hpp
/**
 * @file MenuItem.hpp
 * @brief Declares MenuItem control for menus and context menus with keyboard gesture hints, ICommand binding, and submenu support.
 *        宣告選單項目控制項 (MenuItem)，支援標題、快速鍵提示、ICommand 命令綁定與巢狀次級選單功能。
 */

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/ContentControl.hpp"
#include "ui/mvvm/ICommand.hpp"

namespace cppui {
namespace controls {

class Popup;

/// <summary>
/// Menu item control (MenuItem) supporting header text, input gesture hints,
/// ICommand binding, click handlers, and nested submenus.
/// 選單項目控制項 (MenuItem)，支援標題、快速鍵提示、ICommand 命令綁定、點擊事件與巢狀次級選單 (Submenu)。
/// </summary>
class MenuItem : public ContentControl {
public:
    using ClickHandler = std::function<void(MenuItem&)>;

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    MenuItem();

    /// <summary>
    /// Constructs a MenuItem with the specified header text.
    /// 建構具備標題文字之選單項目。
    /// </summary>
    /// <param name="header">Menu header string view. / 選單標題字串視圖。</param>
    explicit MenuItem(compat::string_view header);

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~MenuItem() override;

    /// <summary>
    /// Gets the menu item header text view.
    /// 取得選單項目標題文字視圖。
    /// </summary>
    /// <returns>Header string view. / 標題字串視圖。</returns>
    COMPAT_NODISCARD auto GetHeader() const noexcept -> compat::string_view { return m_header; }

    /// <summary>
    /// Sets the menu item header text.
    /// 設定選單項目標題文字。
    /// </summary>
    /// <param name="header">Header string view. / 標題字串視圖。</param>
    auto SetHeader(compat::string_view header) -> void;

    /// <summary>
    /// Gets the input gesture hint text view (e.g., "Ctrl+C").
    /// 取得快捷鍵手勢提示文字視圖 (如 "Ctrl+C")。
    /// </summary>
    /// <returns>Input gesture string view. / 快捷鍵提示字串視圖。</returns>
    COMPAT_NODISCARD auto GetInputGestureText() const noexcept -> compat::string_view { return m_inputGestureText; }

    /// <summary>
    /// Sets the input gesture hint text.
    /// 設定快捷鍵手勢提示文字。
    /// </summary>
    /// <param name="text">Gesture hint string view. / 提示字串視圖。</param>
    auto SetInputGestureText(compat::string_view text) -> void;

    /// <summary>
    /// Gets the bound MVVM command interface pointer.
    /// 取得關聯之 MVVM 命令介面指標。
    /// </summary>
    /// <returns>ICommand shared pointer. / ICommand 智慧指標。</returns>
    COMPAT_NODISCARD auto GetCommand() const noexcept -> std::shared_ptr<mvvm::ICommand> { return m_command; }

    /// <summary>
    /// Sets the bound MVVM command.
    /// 設定關聯之 MVVM 命令。
    /// </summary>
    /// <param name="command">ICommand shared pointer. / ICommand 智慧指標。</param>
    auto SetCommand(std::shared_ptr<mvvm::ICommand> command) -> void;

    /// <summary>
    /// Queries whether this menu item contains nested submenu items.
    /// 查詢是否包含次級選單項目。
    /// </summary>
    /// <returns>True if submenu items exist; otherwise false. / 若包含次級選單傳回 true。</returns>
    COMPAT_NODISCARD auto HasSubmenu() const noexcept -> bool { return !m_submenuItems.empty(); }

    /// <summary>
    /// Appends a nested submenu item.
    /// 新增次級選單子項目。
    /// </summary>
    /// <param name="item">Submenu MenuItem shared pointer; must not be nullptr. / 次級 MenuItem 智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when item is nullptr. / 當 item 為 nullptr 時擲出。</exception>
    auto AddMenuItem(std::shared_ptr<MenuItem> item) -> void;

    /// <summary>
    /// Removes a nested submenu item.
    /// 移除次級選單子項目。
    /// </summary>
    /// <param name="item">MenuItem shared pointer to remove. / 待移除之 MenuItem 智慧指標。</param>
    auto RemoveMenuItem(const std::shared_ptr<MenuItem>& item) -> void;

    /// <summary>
    /// Gets the list of nested submenu items.
    /// 取得次級選單項目陣列清單。
    /// </summary>
    /// <returns>Const reference to the submenu item vector. / MenuItem 陣列引用。</returns>
    COMPAT_NODISCARD auto GetSubmenuItems() const noexcept -> const std::vector<std::shared_ptr<MenuItem>>& {
        return m_submenuItems;
    }

    /// <summary>
    /// Queries whether the menu item is currently highlighted.
    /// 查詢當前是否處於游標反白突顯狀態。
    /// </summary>
    /// <returns>True if highlighted; otherwise false. / 若反白傳回 true。</returns>
    COMPAT_NODISCARD auto IsHighlighted() const noexcept -> bool { return m_isHighlighted; }

    /// <summary>
    /// Sets the highlight state of the menu item.
    /// 設定游標反白狀態。
    /// </summary>
    /// <param name="value">True to highlight; false to clear. / true 反白，false 取消。</param>
    auto SetHighlighted(bool value) -> void;

    /// <summary>
    /// Opens the nested submenu popup overlay.
    /// 展開次級選單浮層。
    /// </summary>
    auto OpenSubmenu() -> void;

    /// <summary>
    /// Closes the nested submenu popup overlay.
    /// 收合次級選單浮層。
    /// </summary>
    auto CloseSubmenu() -> void;

    /// <summary>
    /// Registers a click event callback for this menu item.
    /// 註冊選單點擊事件回呼。
    /// </summary>
    /// <param name="handler">Click handler callback. / 點擊回呼委派。</param>
    auto AddClickHandler(ClickHandler handler) -> void;

    /// <summary>
    /// Triggers the click action, invoking registered handlers and the bound command.
    /// 觸發點擊操作，執行 Click 事件與關聯 Command。
    /// </summary>
    auto TriggerClick() -> void;

protected:
    /// <summary>
    /// Renders the menu item background highlight, header text, gesture hint, and submenu arrow.
    /// 繪製選單項目底色、文字、快捷鍵與箭頭。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪製上下文引用。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Measures the desired width and height of the menu item.
    /// 測量選單寬高尺寸。
    /// </summary>
    /// <param name="availableSize">Available size constraint. / 可用尺寸約束。</param>
    /// <returns>Desired size. / 期望尺寸大小。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

private:
    // Header text / 選單標題文字
    std::string m_header;
    // Input gesture shortcut hint / 快捷鍵手勢提示文字
    std::string m_inputGestureText;
    // Bound MVVM command / 關聯之 MVVM 命令
    std::shared_ptr<mvvm::ICommand> m_command;
    // Hover highlight state / 懸停反白狀態
    bool m_isHighlighted = false;

    // Nested submenu items / 次級選單子項目集合
    std::vector<std::shared_ptr<MenuItem>> m_submenuItems;
    // Backing popup for nested submenu / 次級選單彈出浮層
    std::shared_ptr<Popup> m_submenuPopup;
    // Registered click handlers / 已註冊之點擊事件處理常式
    std::vector<ClickHandler> m_clickHandlers;
};

} // namespace controls
} // namespace cppui
