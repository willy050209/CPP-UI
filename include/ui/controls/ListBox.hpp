// filepath: include/ui/controls/ListBox.hpp
/**
 * @file ListBox.hpp
 * @brief Declares ListBox control supporting item management, single-selection indexing, virtualization, and keyboard/pointer navigation.
 *        宣告清單方塊控制項 (ListBox)，支援項目增刪、單選索引、視區虛擬化排版與鍵盤/滑鼠巡覽。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/controls/Control.hpp"
#include "ui/input/RoutedEvent.hpp"

namespace cppui {
namespace controls {

/// <summary>
/// List box control (ListBox) supporting item collection management, single selection
/// (SelectedIndex / SelectedItem), virtualization, pointer clicks, and keyboard navigation.
/// 清單方塊控制項 (ListBox)，支援文字項目清單維護、單選選取 (SelectedIndex / SelectedItem)、滑鼠點擊與鍵盤導航。
/// </summary>
class ListBox : public Control {
public:
    static const input::RoutedEvent SelectedIndexChangedEvent;

    /// <summary>
    /// Constructs a default ListBox control.
    /// 建構預設清單方塊控制項。
    /// </summary>
    ListBox();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~ListBox() override = default;

    /// <summary>
    /// Appends an item to the end of the list.
    /// 於清單末端新增一個項目。
    /// </summary>
    /// <param name="item">Item text view. / 項目文字視圖。</param>
    auto AddItem(compat::string_view item) -> void;

    /// <summary>
    /// Inserts an item at the specified index.
    /// 於指定索引位置插入一個項目。
    /// </summary>
    /// <param name="index">Zero-based insertion index. / 欲插入之索引位置。</param>
    /// <param name="item">Item text view. / 項目文字視圖。</param>
    /// <exception cref="std::out_of_range">Thrown when index exceeds item count. / 當 index 大於項目總數時擲出。</exception>
    auto InsertItem(std::size_t index, compat::string_view item) -> void;

    /// <summary>
    /// Removes the item at the specified index.
    /// 移除指定索引位置之項目。
    /// </summary>
    /// <param name="index">Zero-based index to remove. / 欲移除之索引位置。</param>
    /// <exception cref="std::out_of_range">Thrown when index is out of bounds. / 當 index 大於或等於項目總數時擲出。</exception>
    auto RemoveItem(std::size_t index) -> void;

    /// <summary>
    /// Removes all items from the list.
    /// 清空所有清單項目。
    /// </summary>
    auto ClearItems() -> void;

    /// <summary>
    /// Gets the total number of items in the list.
    /// 取得目前清單之項目總數。
    /// </summary>
    /// <returns>Item count. / 項目數量。</returns>
    COMPAT_NODISCARD auto GetItemCount() const noexcept -> std::size_t { return m_items.size(); }

    /// <summary>
    /// Gets the text of the item at the specified index.
    /// 取得指定索引之項目文字。
    /// </summary>
    /// <param name="index">Zero-based item index. / 項目索引。</param>
    /// <returns>Item string view. / 項目字串視圖。</returns>
    /// <exception cref="std::out_of_range">Thrown when index is out of range. / 當 index 超出範圍時擲出。</exception>
    COMPAT_NODISCARD auto GetItem(std::size_t index) const -> compat::string_view;

    /// <summary>
    /// Gets the currently selected item index (-1 indicates no selection).
    /// 取得目前選取項目之索引 (-1 表示無選取)。
    /// </summary>
    /// <returns>Selected index. / 選取索引。</returns>
    COMPAT_NODISCARD auto GetSelectedIndex() const noexcept -> std::int32_t { return m_selectedIndex; }

    /// <summary>
    /// Sets the currently selected item index (-1 clears selection).
    /// 設定目前選取項目之索引 (-1 表示清除選取)。
    /// </summary>
    /// <param name="index">Target selection index. / 欲選取之索引。</param>
    /// <exception cref="std::out_of_range">Thrown when index is less than -1 or >= item count. / 當 index 小於 -1 或大於等於項目總數時擲出。</exception>
    auto SetSelectedIndex(std::int32_t index) -> void;

    /// <summary>
    /// Gets the currently selected item text (returns empty view if none selected).
    /// 取得目前選取之項目文字 (若未選取回傳空字串)。
    /// </summary>
    /// <returns>Selected item string view. / 選取文字視圖。</returns>
    COMPAT_NODISCARD auto GetSelectedItem() const noexcept -> compat::string_view;

    /// <summary>
    /// Searches for and selects the first matching item by text (sets -1 if not found).
    /// 依文字內容搜尋並選取第一個相符項目 (找不到則設為 -1)。
    /// </summary>
    /// <param name="item">Item text to select. / 欲選取之項目文字。</param>
    auto SetSelectedItem(compat::string_view item) -> void;

    /// <summary>
    /// Gets the display height of each item row in pixels.
    /// 取得單一項目之顯示高度 (像素)。
    /// </summary>
    /// <returns>Item height in pixels. / 高度數值。</returns>
    COMPAT_NODISCARD auto GetItemHeight() const noexcept -> float { return m_itemHeight; }

    /// <summary>
    /// Sets the display height of each item row in pixels.
    /// 設定單一項目之顯示高度 (像素)。
    /// </summary>
    /// <param name="height">Row height in pixels; must be greater than 0.0f. / 高度數值，必須大於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when height is less than or equal to 0.0f. / 當 height 小於或等於 0.0f 時擲出。</exception>
    auto SetItemHeight(float height) -> void;

    /// <summary>
    /// Queries whether viewport virtualization is enabled.
    /// 查詢是否啟用視區虛擬化排版 (Virtualization)。
    /// </summary>
    /// <returns>True if enabled; otherwise false. / 若啟用傳回 true。</returns>
    COMPAT_NODISCARD auto IsVirtualizationEnabled() const noexcept -> bool { return m_virtualizationEnabled; }

    /// <summary>
    /// Enables or disables viewport virtualization.
    /// 設定是否啟用視區虛擬化排版。
    /// </summary>
    /// <param name="enable">True to enable virtualization; false to render all items. / true 啟用虛擬化 (支援 10 萬筆數據)，false 完整繪製。</param>
    auto SetVirtualizationEnabled(bool enable) -> void;

    /// <summary>
    /// Gets the current vertical scroll offset in pixels.
    /// 取得當前垂直滾動偏移量 (像素)。
    /// </summary>
    /// <returns>Scroll offset in pixels. / 滾動偏移值。</returns>
    COMPAT_NODISCARD auto GetScrollOffset() const noexcept -> float { return m_scrollOffset; }

    /// <summary>
    /// Sets the vertical scroll offset.
    /// 設定垂直滾動偏移量。
    /// </summary>
    /// <param name="offset">Scroll offset in pixels. / 滾動偏移值。</param>
    auto SetScrollOffset(float offset) -> void;

    /// <summary>
    /// Scrolls the viewport so that the item at the specified index is visible.
    /// 將指定索引之項目滾動至可視區域內。
    /// </summary>
    /// <param name="index">Item index. / 項目索引。</param>
    auto ScrollIntoView(std::int32_t index) -> void;

    /// <summary>
    /// Registers a handler for the SelectedIndexChanged routed event.
    /// 註冊選取索引變更事件處理常式。
    /// </summary>
    /// <param name="handler">Callback receiving the newly selected index. / 回呼常式，接收最新選取索引。</param>
    auto OnSelectedIndexChanged(std::function<void(std::int32_t)> handler) -> void;

    /// <summary>
    /// Measures the desired size of the ListBox.
    /// 排版測量階段，計算清單期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the ListBox background, border, visible items, and selection highlight.
    /// 繪製清單背景、邊框與各項目文字/選取高亮。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme color tokens to the ListBox.
    /// 套用主題規格代幣。
    /// </summary>
    /// <param name="theme">Theme reference. / 主題引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Registers pointer and keyboard navigation handlers.
    /// 註冊指標點擊、滾輪與鍵盤導航事件處理常式。
    /// </summary>
    auto InitializeHandlers() -> void;

    /// <summary>
    /// Raises the SelectedIndexChanged routed event.
    /// 觸發選取索引變更路由事件。
    /// </summary>
    auto RaiseSelectedIndexChanged() -> void;

    // Stored item label strings / 清單項目文字集合
    std::vector<std::string> m_items;
    // Currently selected index (-1 for none) / 當前選取索引 (-1 表示未選取)
    std::int32_t             m_selectedIndex = -1;
    // Height per item row in pixels / 單一項目列高度 (像素)
    float                    m_itemHeight = 24.0f;
    // Current vertical scroll offset / 當前垂直滾動偏移量
    float                    m_scrollOffset = 0.0f;
    // Viewport virtualization flag / 視區虛擬化開關
    bool                     m_virtualizationEnabled = true;
    // Selection highlight background color / 選取反白背景色彩
    core::Color              m_selectionColor;
    // Selection foreground text color / 選取項目文字色彩
    core::Color              m_selectionTextColor;
};

} // namespace controls
} // namespace cppui
