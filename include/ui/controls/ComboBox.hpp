// filepath: include/ui/controls/ComboBox.hpp
/**
 * @file ComboBox.hpp
 * @brief Declares ComboBox dropdown selection control combining a compact display box and a floating item Popup.
 *        宣告下拉選單控制項 (ComboBox)，結合文字顯示框與浮動下拉項目清單 Popup，支援選取與變更通知。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/controls/Popup.hpp"

namespace cppui {
namespace layout {
class StackPanel;
} // namespace layout

namespace controls {

/// <summary>
/// Dropdown selection control (ComboBox) combining a display field, dropdown button,
/// and floating item list Popup with smart boundary flipping and selection events.
/// 下拉選單控制項 (ComboBox)，組合文字顯示方塊、下拉按鈕與浮動項目清單 Popup，支援智慧翻轉與選取變更通知。
/// </summary>
class ComboBox : public Control {
public:
    using SelectionChangedHandler = std::function<void(ComboBox&, std::int32_t)>;

    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    ComboBox();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ComboBox() override;

    /// <summary>
    /// Appends a plain-text option item.
    /// 新增純文字選項項目。
    /// </summary>
    /// <param name="text">Option text view. / 選項文字視圖。</param>
    auto AddItem(compat::string_view text) -> void;

    /// <summary>
    /// Inserts a plain-text option item at the specified index.
    /// 插入純文字選項項目至指定索引。
    /// </summary>
    /// <param name="index">Target insertion index. / 目標索引。</param>
    /// <param name="text">Option text view. / 選項文字視圖。</param>
    auto InsertItem(std::size_t index, compat::string_view text) -> void;

    /// <summary>
    /// Removes the option item at the specified index.
    /// 移除指定索引之選項項目。
    /// </summary>
    /// <param name="index">Zero-based index to remove. / 欲移除之索引。</param>
    auto RemoveItem(std::size_t index) -> void;

    /// <summary>
    /// Removes all option items.
    /// 清除所有選項項目。
    /// </summary>
    auto ClearItems() -> void;

    /// <summary>
    /// Gets the total number of option items.
    /// 取得選項項目總數。
    /// </summary>
    /// <returns>Item count. / 項目數量。</returns>
    COMPAT_NODISCARD auto GetItemCount() const noexcept -> std::size_t { return m_items.size(); }

    /// <summary>
    /// Gets the option item text at the specified index.
    /// 依索引取得選項項目文字。
    /// </summary>
    /// <param name="index">Zero-based item index. / 項目索引。</param>
    /// <returns>Option text view, or empty view if out of range. / 選項文字視圖，若越界回傳空視圖。</returns>
    COMPAT_NODISCARD auto GetItem(std::size_t index) const -> compat::string_view;

    /// <summary>
    /// Gets the currently selected index.
    /// 取得當前選取之索引。
    /// </summary>
    /// <returns>Selected index, or -1 if none selected. / 選取索引，未選取傳回 -1。</returns>
    COMPAT_NODISCARD auto GetSelectedIndex() const noexcept -> std::int32_t { return m_selectedIndex; }

    /// <summary>
    /// Sets the currently selected index.
    /// 設定當前選取之索引。
    /// </summary>
    /// <param name="index">Selected index (-1 clears selection). / 選取索引 (-1 清除選取)。</param>
    auto SetSelectedIndex(std::int32_t index) -> void;

    /// <summary>
    /// Gets the currently selected option text.
    /// 取得當前選取之選項項目文字。
    /// </summary>
    /// <returns>Selected text view. / 選取文字視圖。</returns>
    COMPAT_NODISCARD auto GetSelectedItem() const -> compat::string_view;

    /// <summary>
    /// Queries whether the dropdown list popup is currently open.
    /// 查詢下拉清單是否處於展開狀態。
    /// </summary>
    /// <returns>True if open; otherwise false. / 若已展開傳回 true。</returns>
    COMPAT_NODISCARD auto IsDropDownOpen() const noexcept -> bool;

    /// <summary>
    /// Sets the open or closed state of the dropdown list popup.
    /// 設定下拉清單展開或收合狀態。
    /// </summary>
    /// <param name="open">True to open; false to close. / true 展開，false 收合。</param>
    auto SetIsDropDownOpen(bool open) -> void;

    /// <summary>
    /// Registers a callback invoked when the selected index changes.
    /// 註冊選取變更事件回呼。
    /// </summary>
    /// <param name="handler">Selection changed callback. / 事件委派常式。</param>
    auto AddSelectionChangedHandler(SelectionChangedHandler handler) -> void;

protected:
    /// <summary>
    /// Renders the ComboBox frame, selected text, and dropdown arrow.
    /// 繪製 ComboBox 框體、選取文字與下拉箭頭。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪製上下文引用。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Measures the desired size of the ComboBox.
    /// 測量 ComboBox 期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size constraint. / 可用尺寸約束。</param>
    /// <returns>Desired size. / 期望尺寸大小。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

private:
    /// <summary>
    /// Rebuilds the dropdown panel's MenuItem children from the current item list.
    /// 根據目前項目清單重建下拉面板內的 MenuItem 子元件。
    /// </summary>
    auto RebuildDropdownItems() -> void;

    // Stored option strings / 選項字串集合
    std::vector<std::string> m_items;
    // Currently selected index (-1 for none) / 當前選取索引 (-1 表示未選取)
    std::int32_t m_selectedIndex = -1;
    // Pointer hover state / 游標懸停狀態
    bool m_isHovered = false;

    // Backing dropdown popup / 下拉選單彈出浮層
    std::shared_ptr<Popup> m_dropdownPopup;
    // Vertical stack panel inside dropdown popup / 下拉浮層內部垂直堆疊面板
    std::shared_ptr<layout::StackPanel> m_dropdownPanel;
    // Registered selection change handlers / 已註冊之選取變更回呼清單
    std::vector<SelectionChangedHandler> m_selectionHandlers;
};

} // namespace controls
} // namespace cppui
