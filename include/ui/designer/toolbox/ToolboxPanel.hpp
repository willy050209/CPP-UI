// filepath: include/ui/designer/toolbox/ToolboxPanel.hpp
/**
 * @file ToolboxPanel.hpp
 * @brief Visual form designer vertical categorized widget toolbox control.
 *        視覺化表單設計器垂直分類控制項工具箱 (ToolboxPanel)。
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/controls/Control.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {
namespace toolbox {

/// <summary>
/// Toolbox widget entry specification.
/// 工具箱控制項項目規格 (ToolboxItem)。
/// </summary>
struct ToolboxItem {
    // AST widget node type / AST 控制項節點型別
    NodeType type;
    // Icon glyph or emoji / 圖示符號
    std::string icon;
    // Localized display name / 顯示名稱
    std::string displayName;
    // English search name / 英文搜尋名稱
    std::string englishName;
};

/// <summary>
/// Collapsible toolbox category group specification.
/// 工具箱分類分組規格，支援收合與展開 (ToolboxCategory)。
/// </summary>
struct ToolboxCategory {
    // Category header title / 分類標題名稱
    std::string name;
    // Whether the category is currently expanded / 是否處於展開狀態
    bool isExpanded = true;
    // Items contained in this category / 分類內含之控制項清單
    std::vector<ToolboxItem> items;
};

/// <summary>
/// Callback delegate type invoked when a toolbox item is drag-dropped.
/// 拖曳放置回呼常式委派型別 (ItemDropCallback)。
/// </summary>
using ItemDropCallback = std::function<void(NodeType type, const core::Point& dropPoint)>;

/// <summary>
/// Vertical categorized collapsible widget toolbox panel (ToolboxPanel).
/// Provides categorized controls, collapsible sections, live search filtering,
/// click-to-arm selection, double-click quick add, and drag-and-drop placement.
/// 垂直清單分類控制項工具箱面板 (ToolboxPanel)。
/// 提供常用控制項、版面容器、資料與集合、元件與對話框之清晰分類、
/// 可摺疊項目、即時搜尋過濾、按鈕武裝放置與滑鼠拖曳放置能力。
/// </summary>
class CPPUI_API ToolboxPanel : public controls::Control {
public:
    /// <summary>
    /// Constructs a vertical categorized ToolboxPanel instance.
    /// 建構垂直分類工具箱面板實例。
    /// </summary>
    ToolboxPanel();

    /// <summary>
    /// Virtual destructor defined in .cpp where Impl is complete.
    /// 虛擬解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~ToolboxPanel() override;

    ToolboxPanel(const ToolboxPanel&) = delete;
    auto operator=(const ToolboxPanel&) -> ToolboxPanel& = delete;
    ToolboxPanel(ToolboxPanel&&) = delete;
    auto operator=(ToolboxPanel&&) -> ToolboxPanel& = delete;

    /// <summary>
    /// Returns all toolbox categories.
    /// 取得當前所有分類分組。
    /// </summary>
    /// <returns>Const reference to category vector. / 分類群組唯讀參照。</returns>
    COMPAT_NODISCARD auto GetCategories() const noexcept -> const std::vector<ToolboxCategory>&;

    /// <summary>
    /// Sets the expanded or collapsed state of a category by index.
    /// 設定分類展開或摺疊狀態。
    /// </summary>
    /// <param name="categoryIndex">Category index. / 分類索引。</param>
    /// <param name="expanded">True to expand, false to collapse. / true 為展開，false 為摺疊。</param>
    auto SetCategoryExpanded(std::size_t categoryIndex, bool expanded) -> void;

    /// <summary>
    /// Toggles the expanded/collapsed state of a category by index.
    /// 切換分類展開/摺疊狀態。
    /// </summary>
    /// <param name="categoryIndex">Category index. / 分類索引。</param>
    auto ToggleCategory(std::size_t categoryIndex) -> void;

    /// <summary>
    /// Returns the currently selected/armed widget NodeType.
    /// 取得目前選取/武裝的控制項型別。
    /// </summary>
    /// <returns>Selected NodeType, or nullopt if none. / NodeType 數值，若未選取則為 nullopt。</returns>
    COMPAT_NODISCARD auto GetSelectedType() const noexcept -> compat::optional<NodeType>;

    /// <summary>
    /// Sets the currently selected/armed widget NodeType.
    /// 設定目前選取/武裝的控制項型別。
    /// </summary>
    /// <param name="type">Node type optional. / 節點型別。</param>
    auto SetSelectedType(compat::optional<NodeType> type) -> void;

    /// <summary>
    /// Sets the search filter keyword for live filtering of toolbox items.
    /// 設定搜尋關鍵字以即時過濾控制項。
    /// </summary>
    /// <param name="filter">Search filter view. / 搜尋字串視圖。</param>
    auto SetFilterText(compat::string_view filter) -> void;

    /// <summary>
    /// Returns the current search filter string view.
    /// 取得當前搜尋過濾字串視圖。
    /// </summary>
    /// <returns>Filter string view. / 過濾字串視圖。</returns>
    COMPAT_NODISCARD auto GetFilterText() const noexcept -> compat::string_view;

    /// <summary>
    /// Sets the toolbox font zoom scale factor.
    /// 設定工具箱字體縮放比例。
    /// </summary>
    /// <param name="scale">Zoom scale factor (default 1.0f). / 縮放倍率 (預設 1.0f)。</param>
    auto SetFontScale(float scale) -> void;

    /// <summary>
    /// Returns the current toolbox font zoom scale factor.
    /// 取得工具箱當前字體縮放比例。
    /// </summary>
    /// <returns>Zoom scale factor. / 縮放倍率。</returns>
    COMPAT_NODISCARD auto GetFontScale() const noexcept -> float;

    /// <summary>
    /// Registers a callback invoked when a toolbox item is double-clicked.
    /// 註冊雙擊項目回呼（快捷新增至中央畫布）。
    /// </summary>
    /// <param name="callback">Double-click callback function. / 回呼常式。</param>
    auto OnItemDoubleClicked(std::function<void(NodeType)> callback) -> void;

    /// <summary>
    /// Registers a callback invoked when a toolbox item is drag-dropped.
    /// 註冊項目拖曳釋放回呼常式。
    /// </summary>
    /// <param name="callback">Item drop callback. / 拖曳放置回呼常式。</param>
    auto OnItemDropped(ItemDropCallback callback) -> void;

    /// <summary>
    /// Public pointer pressed handler for manual dispatch and testing.
    /// 公開指標按下事件處理常式（供手動觸發與測試）。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto HandlePointerPressed(input::PointerEventArgs& e) -> void;

    /// <summary>
    /// Public pointer moved handler for manual dispatch and testing.
    /// 公開指標移動事件處理常式（供手動觸發與測試）。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto HandlePointerMoved(input::PointerEventArgs& e) -> void;

    /// <summary>
    /// Public pointer released handler for manual dispatch and testing.
    /// 公開指標釋放事件處理常式（供手動觸發與測試）。
    /// </summary>
    /// <param name="e">Pointer event arguments. / 指標事件引數。</param>
    auto HandlePointerReleased(input::PointerEventArgs& e) -> void;

protected:
    /// <summary>
    /// Renders toolbox categories, items, armed indicators, and scrollbar.
    /// 繪製工具箱分類標頭、控制項列表、選取狀態與滾動條。
    /// </summary>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Core pointer pressed handler.
    /// 核心指標按下處理常式。
    /// </summary>
    auto OnPointerPressedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer moved handler.
    /// 核心指標移動處理常式。
    /// </summary>
    auto OnPointerMovedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer released handler.
    /// 核心指標釋放處理常式。
    /// </summary>
    auto OnPointerReleasedCore(input::PointerEventArgs& e) -> void override;

    /// <summary>
    /// Core pointer wheel handler.
    /// 核心指標滾輪處理常式。
    /// </summary>
    auto OnPointerWheelCore(input::PointerEventArgs& e) -> void override;

private:
    struct Impl;
    // Deep const-propagating Pimpl pointer / 深層常數傳播之 Pimpl 指標
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace toolbox
} // namespace designer
} // namespace cppui
