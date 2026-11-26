// filepath: include/ui/controls/TreeView.hpp
/**
 * @file TreeView.hpp
 * @brief Declares hierarchical TreeView and TreeViewItem controls supporting expand/collapse, indentation, lazy loading, and selection changes.
 *        宣告階層樹狀檢視控制項 (TreeView) 與樹狀節點 (TreeViewItem)，支援展開/收合、層級縮排、延遲載入與選取變更。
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
#include "ui/input/RoutedEvent.hpp"

namespace cppui {
namespace controls {

class TreeView;

/// <summary>
/// Hierarchical tree node item (TreeViewItem) supporting text labels, expand/collapse state,
/// child nodes, parent back-pointer, and lazy-loading expansion callbacks.
/// 樹狀節點項目 (TreeViewItem)，支援標題文字、展開/收合狀態、子節點集合、父節點指標與延遲載入回呼。
/// </summary>
class TreeViewItem {
public:
    using ExpandingHandler = std::function<void(TreeViewItem&)>;

    /// <summary>
    /// Constructs a default empty tree node.
    /// 建構預設空白樹狀節點。
    /// </summary>
    TreeViewItem();

    /// <summary>
    /// Constructs a tree node with the specified label text.
    /// 建構具備指定標題文字之樹狀節點。
    /// </summary>
    /// <param name="text">Node label text view. / 節點標題文字。</param>
    explicit TreeViewItem(compat::string_view text);

    /// <summary>
    /// Destructor.
    /// 解構子。
    /// </summary>
    ~TreeViewItem() = default;

    /// <summary>
    /// Gets the node label text view.
    /// 取得節點文字。
    /// </summary>
    /// <returns>Label text view. / 文字視圖。</returns>
    COMPAT_NODISCARD auto GetText() const noexcept -> compat::string_view { return m_text; }

    /// <summary>
    /// Sets the node label text.
    /// 設定節點文字。
    /// </summary>
    /// <param name="text">Label text view to assign. / 欲設定之文字。</param>
    auto SetText(compat::string_view text) -> void;

    /// <summary>
    /// Queries whether the node is currently expanded.
    /// 查詢節點是否處於展開狀態。
    /// </summary>
    /// <returns>True if expanded; otherwise false. / 若展開傳回 true。</returns>
    COMPAT_NODISCARD auto IsExpanded() const noexcept -> bool { return m_isExpanded; }

    /// <summary>
    /// Sets the node expanded or collapsed state, triggering lazy loading on first expansion.
    /// 設定節點展開或收合狀態，首次展開時觸發延遲載入回呼。
    /// </summary>
    /// <param name="expanded">True to expand; false to collapse. / true 為展開，false 為收合。</param>
    auto SetExpanded(bool expanded) -> void;

    /// <summary>
    /// Queries whether the node has any child items.
    /// 查詢節點是否擁有子項目。
    /// </summary>
    /// <returns>True if child items exist; otherwise false. / 若擁有子項目傳回 true。</returns>
    COMPAT_NODISCARD auto HasChildren() const noexcept -> bool { return !m_items.empty(); }

    /// <summary>
    /// Gets the list of child nodes.
    /// 取得子節點清單。
    /// </summary>
    /// <returns>Const reference to child node shared pointer vector. / 子節點智慧指標清單。</returns>
    COMPAT_NODISCARD auto GetItems() const noexcept -> const std::vector<std::shared_ptr<TreeViewItem>>& { return m_items; }

    /// <summary>
    /// Creates and appends a text child item under this node.
    /// 於當前節點下新增文字子項目。
    /// </summary>
    /// <param name="text">Child node label text. / 子項目標題文字。</param>
    /// <returns>Shared pointer to the newly created child item. / 新建立之子項目指標。</returns>
    auto AddItem(compat::string_view text) -> std::shared_ptr<TreeViewItem>;

    /// <summary>
    /// Appends an existing child node under this node.
    /// 於當前節點下掛載子節點。
    /// </summary>
    /// <param name="item">Child TreeViewItem shared pointer; must not be nullptr. / 欲新增之子節點實例。</param>
    /// <exception cref="std::invalid_argument">Thrown when item is nullptr. / 當 item 為空時擲出。</exception>
    auto AddItem(std::shared_ptr<TreeViewItem> item) -> void;

    /// <summary>
    /// Removes a specific child node from this node.
    /// 移除指定之子節點。
    /// </summary>
    /// <param name="item">Child node shared pointer to remove. / 欲移除之子節點。</param>
    auto RemoveItem(const std::shared_ptr<TreeViewItem>& item) -> void;

    /// <summary>
    /// Removes all child nodes from this node.
    /// 清除所有子節點。
    /// </summary>
    auto ClearItems() -> void;

    /// <summary>
    /// Gets the parent node pointer (nullptr for root nodes).
    /// 取得父節點指標 (若為根節點則傳回 nullptr)。
    /// </summary>
    /// <returns>Parent node pointer. / 父節點指標。</returns>
    COMPAT_NODISCARD auto GetParent() const noexcept -> TreeViewItem* { return m_parent; }

    /// <summary>
    /// Sets the parent node pointer.
    /// 設定父節點指標。
    /// </summary>
    /// <param name="parent">Parent node pointer. / 父節點指標。</param>
    auto SetParent(TreeViewItem* parent) noexcept -> void { m_parent = parent; }

    /// <summary>
    /// Sets the lazy-loading expansion callback invoked upon first expansion.
    /// 設定展開回呼處理常式 (用於延遲載入 Lazy Loading)。
    /// </summary>
    /// <param name="handler">Expanding handler callback. / 回呼常式。</param>
    auto SetExpandingHandler(ExpandingHandler handler) -> void { m_expandingHandler = std::move(handler); }

    /// <summary>
    /// Triggers the lazy-loading expansion callback once if not yet invoked.
    /// 觸發展開處理回呼。
    /// </summary>
    auto TriggerExpanding() -> void;

    /// <summary>
    /// Queries whether a lazy-loading expanding handler has been configured.
    /// 查詢是否已配置展開回呼。
    /// </summary>
    /// <returns>True if configured; otherwise false. / 若已設定傳回 true。</returns>
    COMPAT_NODISCARD auto HasExpandingHandler() const noexcept -> bool { return static_cast<bool>(m_expandingHandler); }

private:
    // Node display text / 節點顯示文字
    std::string m_text;
    // Expansion state flag / 展開狀態旗標
    bool m_isExpanded = false;
    // Whether lazy-loading expanding handler was already triggered / 是否已觸發過延遲載入展開回呼
    bool m_expandingTriggered = false;
    // Non-owning pointer to parent node / 指向父節點之非擁有指標
    TreeViewItem* m_parent = nullptr;
    // Child node collection / 子節點集合
    std::vector<std::shared_ptr<TreeViewItem>> m_items;
    // Lazy-loading callback / 延遲載入回呼函式
    ExpandingHandler m_expandingHandler;
};

/// <summary>
/// Flattened visible tree node descriptor used for viewport slicing and hit-testing.
/// 扁平化可見節點結構，用於視區運算與點擊命中測試。
/// </summary>
struct TreeViewFlatNode {
    // Pointer to the visible TreeViewItem / 可見樹狀節點指標
    TreeViewItem* item = nullptr;
    // Zero-based indentation depth level / 從 0 起算之階層縮排深度
    std::uint32_t level = 0;
};

/// <summary>
/// Hierarchical tree view control (TreeView) supporting node expand/collapse arrows,
/// indentation, lazy loading, virtualized viewport slicing, and selection changes.
/// 樹狀檢視控制項 (TreeView)，支援階層樹狀節點、展開與收合箭頭、縮排、延遲載入 (Lazy Loading) 與選取項目變更。
/// </summary>
class TreeView : public Control {
public:
    using SelectionChangedHandler = std::function<void(TreeViewItem*)>;

    /// <summary>
    /// Constructs a default TreeView control.
    /// 建構預設樹狀檢視控制項。
    /// </summary>
    TreeView();

    /// <summary>
    /// Virtual destructor.
    /// 虛擬解構子。
    /// </summary>
    ~TreeView() override = default;

    /// <summary>
    /// Gets the list of root-level tree items.
    /// 取得根層級項目清單。
    /// </summary>
    /// <returns>Const reference to root node shared pointer vector. / 根節點智慧指標清單。</returns>
    COMPAT_NODISCARD auto GetItems() const noexcept -> const std::vector<std::shared_ptr<TreeViewItem>>& { return m_rootItems; }

    /// <summary>
    /// Creates and appends a root-level text item.
    /// 於根層級新增文字項目。
    /// </summary>
    /// <param name="text">Item label text view. / 項目標題文字。</param>
    /// <returns>Shared pointer to the newly created root node. / 新建立之根節點指標。</returns>
    auto AddRootItem(compat::string_view text) -> std::shared_ptr<TreeViewItem>;

    /// <summary>
    /// Appends an existing root-level node.
    /// 於根層級掛載節點。
    /// </summary>
    /// <param name="item">Root TreeViewItem shared pointer; must not be nullptr. / 欲新增之根節點實例。</param>
    /// <exception cref="std::invalid_argument">Thrown when item is nullptr. / 當 item 為空時擲出。</exception>
    auto AddRootItem(std::shared_ptr<TreeViewItem> item) -> void;

    /// <summary>
    /// Removes a specific root node from the TreeView.
    /// 移除指定之根節點。
    /// </summary>
    /// <param name="item">Root node shared pointer to remove. / 欲移除之根節點。</param>
    auto RemoveRootItem(const std::shared_ptr<TreeViewItem>& item) -> void;

    /// <summary>
    /// Clears all root nodes and resets selection state.
    /// 清除所有根節點與選取狀態。
    /// </summary>
    auto ClearItems() -> void;

    /// <summary>
    /// Gets the currently selected node pointer (nullptr if none selected).
    /// 取得當前選定之節點 (若無選取則為 nullptr)。
    /// </summary>
    /// <returns>Selected TreeViewItem pointer. / 選取節點指標。</returns>
    COMPAT_NODISCARD auto GetSelectedItem() const noexcept -> TreeViewItem* { return m_selectedItem; }

    /// <summary>
    /// Sets the currently selected node.
    /// 設定當前選定之節點。
    /// </summary>
    /// <param name="item">Target node pointer (nullptr clears selection). / 目標節點指標。</param>
    auto SetSelectedItem(TreeViewItem* item) -> void;

    /// <summary>
    /// Gets the display height per row in pixels.
    /// 取得單一項目高度 (像素)。
    /// </summary>
    /// <returns>Row height in pixels. / 項目高度。</returns>
    COMPAT_NODISCARD auto GetItemHeight() const noexcept -> float { return m_itemHeight; }

    /// <summary>
    /// Sets the display height per row in pixels.
    /// 設定單一項目高度 (像素)。
    /// </summary>
    /// <param name="height">Row height in pixels; must be greater than 0.0f. / 高度數值，必須大於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when height is less than or equal to 0.0f. / 當 height 小於或等於 0.0f 時擲出。</exception>
    auto SetItemHeight(float height) -> void;

    /// <summary>
    /// Gets the horizontal indentation per hierarchy depth level in pixels.
    /// 取得每層階層之縮排寬度 (像素)。
    /// </summary>
    /// <returns>Indentation width in pixels. / 縮排寬度。</returns>
    COMPAT_NODISCARD auto GetIndentWidth() const noexcept -> float { return m_indentWidth; }

    /// <summary>
    /// Sets the horizontal indentation per hierarchy depth level in pixels.
    /// 設定每層階層之縮排寬度 (像素)。
    /// </summary>
    /// <param name="indent">Indentation width in pixels; must be non-negative. / 縮排數值，必須大於等於 0.0f。</param>
    /// <exception cref="std::invalid_argument">Thrown when indent is negative. / 當 indent 小於 0.0f 時擲出。</exception>
    auto SetIndentWidth(float indent) -> void;

    /// <summary>
    /// Gets the vertical scroll offset in pixels.
    /// 取得垂直滾動偏移量 (像素)。
    /// </summary>
    /// <returns>Scroll offset in pixels. / 滾動偏移值。</returns>
    COMPAT_NODISCARD auto GetScrollOffset() const noexcept -> float { return m_scrollOffset; }

    /// <summary>
    /// Sets the vertical scroll offset in pixels.
    /// 設定垂直滾動偏移量。
    /// </summary>
    /// <param name="offset">Scroll offset in pixels. / 滾動偏移值。</param>
    auto SetScrollOffset(float offset) -> void;

    /// <summary>
    /// Registers a callback invoked when the selected node changes.
    /// 註冊選取項目變更事件處理常式。
    /// </summary>
    /// <param name="handler">Selection changed callback. / 回呼常式。</param>
    auto OnSelectedItemChanged(SelectionChangedHandler handler) -> void;

    /// <summary>
    /// Collects all currently visible (expanded) nodes in flattened display order.
    /// 取得所有目前在視覺上可見（展開）的扁平化節點清單。
    /// </summary>
    /// <returns>Vector of flattened visible nodes. / 扁平化節點陣列。</returns>
    COMPAT_NODISCARD auto GetFlattenedVisibleItems() const -> std::vector<TreeViewFlatNode>;

    /// <summary>
    /// Measures the desired size of the TreeView.
    /// 排版測量階段，計算樹狀檢視期望尺寸。
    /// </summary>
    /// <param name="availableSize">Available size from parent. / 父容器可用尺寸。</param>
    /// <returns>Desired size. / 期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Renders the TreeView background, border, expand arrows, and item labels.
    /// 繪製樹狀背景、階層箭頭與項目文字。
    /// </summary>
    /// <param name="dc">DrawingContext reference. / 繪圖上下文。</param>
    auto OnRender(rendering::DrawingContext& dc) -> void override;

    /// <summary>
    /// Applies theme color tokens to the TreeView.
    /// 套用主題規格代幣。
    /// </summary>
    /// <param name="theme">Theme reference. / 主題引用。</param>
    auto ApplyTheme(const theme::Theme& theme) -> void override;

private:
    /// <summary>
    /// Registers pointer and keyboard navigation handlers.
    /// 註冊滑鼠點擊、滾輪與鍵盤導航事件處理常式。
    /// </summary>
    auto InitializeHandlers() -> void;

    /// <summary>
    /// Recursively flattens a node and its expanded descendants into the output vector.
    /// 遞迴扁平化節點及其已展開之後代至輸出陣列。
    /// </summary>
    /// <param name="item">Node pointer to visit. / 欲走訪之節點指標。</param>
    /// <param name="level">Current depth level. / 當前階層深度。</param>
    /// <param name="out">Output flattened node vector. / 輸出扁平化節點陣列。</param>
    auto FlattenItemRecursive(TreeViewItem* item, std::uint32_t level, std::vector<TreeViewFlatNode>& out) const -> void;

    // Root-level tree nodes / 根層級樹狀節點集合
    std::vector<std::shared_ptr<TreeViewItem>> m_rootItems;
    // Currently selected node pointer / 當前選取之節點指標
    TreeViewItem* m_selectedItem = nullptr;
    // Row height in pixels / 單一節點列高度 (像素)
    float m_itemHeight = 24.0f;
    // Indentation width per depth level / 每層深度縮排寬度 (像素)
    float m_indentWidth = 20.0f;
    // Vertical scroll offset in pixels / 垂直滾動偏移量
    float m_scrollOffset = 0.0f;
    // Selection highlight background color / 選取反白背景色彩
    core::Color m_selectionColor;
    // Selection foreground text color / 選取項目文字色彩
    core::Color m_selectionTextColor;
    // Selection changed callback / 選取變更回呼函式
    SelectionChangedHandler m_selectionHandler;
};

} // namespace controls
} // namespace cppui
