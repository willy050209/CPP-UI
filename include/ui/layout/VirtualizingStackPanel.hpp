// filepath: include/ui/layout/VirtualizingStackPanel.hpp
/**
 * @file VirtualizingStackPanel.hpp
 * @brief Declares VirtualizingStackPanel, a linear stack layout panel with viewport virtualization
 *        and container recycling for O(1) memory and constant-time visible item realization.
 *        宣告 VirtualizingStackPanel 虛擬化線性堆疊容器，支援視區虛擬化與容器回收重用。
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/layout/Panel.hpp"

namespace cppui {
namespace layout {

/// <summary>
/// Virtualized linear stack panel creating and recycling containers solely within the active viewport.
/// 虛擬化線性堆疊排版容器 (VirtualizingStackPanel)，僅為當前視區內之項目建立與排列 UI 容器，
/// 並透過回收池重用離開視區之容器節點，達成常數時間與空間複雜度。
/// </summary>
class VirtualizingStackPanel : public Panel {
public:
    using ContainerGenerator = std::function<std::shared_ptr<core::UIElement>(std::size_t index)>;
    using ContainerRecycler  = std::function<void(std::size_t index, core::UIElement* container)>;

    /// <summary>
    /// Constructs a virtualizing stack panel with the specified orientation.
    /// 建構虛擬化堆疊容器。
    /// </summary>
    /// <param name="orientation">Stacking orientation, defaulting to Vertical. / 排列方向，預設垂直。</param>
    explicit VirtualizingStackPanel(Orientation orientation = Orientation::Vertical) noexcept;

    /// <summary>
    /// Virtual destructor for VirtualizingStackPanel.
    /// VirtualizingStackPanel 虛擬解構子。
    /// </summary>
    ~VirtualizingStackPanel() override = default;

    /// <summary>
    /// Gets the stacking orientation.
    /// 取得排列方向。
    /// </summary>
    /// <returns>Orientation enum value. / Orientation 列舉值。</returns>
    COMPAT_NODISCARD auto GetOrientation() const noexcept -> Orientation { return m_orientation; }

    /// <summary>
    /// Sets the stacking orientation.
    /// 設定排列方向。
    /// </summary>
    /// <param name="orientation">Orientation enum value. / Orientation 列舉值。</param>
    auto SetOrientation(Orientation orientation) -> void;

    /// <summary>
    /// Gets the total virtual item count.
    /// 取得資料項目總數量。
    /// </summary>
    /// <returns>Total item count. / 項目數量。</returns>
    COMPAT_NODISCARD auto GetItemCount() const noexcept -> std::size_t { return m_itemCount; }

    /// <summary>
    /// Sets the total virtual item count.
    /// 設定資料項目總數量。
    /// </summary>
    /// <param name="count">Total item count. / 項目總數。</param>
    auto SetItemCount(std::size_t count) -> void;

    /// <summary>
    /// Gets the fixed extent per item (height for vertical, width for horizontal).
    /// 取得預設固定項目長度 (垂直為高度，水平為寬度)。
    /// </summary>
    /// <returns>Item extent in pixels. / 長度像素值。</returns>
    COMPAT_NODISCARD auto GetItemExtent() const noexcept -> float { return m_itemExtent; }

    /// <summary>
    /// Sets the fixed extent per item.
    /// 設定預設固定項目長度。
    /// </summary>
    /// <param name="extent">Item extent in pixels (must be positive). / 長度像素值。</param>
    auto SetItemExtent(float extent) -> void;

    /// <summary>
    /// Gets the item height (convenience alias for GetItemExtent).
    /// 取得項目高度 (GetItemExtent 便捷別名)。
    /// </summary>
    /// <returns>Item height in pixels. / 項目高度像素值。</returns>
    COMPAT_NODISCARD auto GetItemHeight() const noexcept -> float { return GetItemExtent(); }

    /// <summary>
    /// Sets the item height (convenience alias for SetItemExtent).
    /// 設定項目高度 (SetItemExtent 便捷別名)。
    /// </summary>
    /// <param name="height">Item height in pixels. / 項目高度像素值。</param>
    auto SetItemHeight(float height) -> void { SetItemExtent(height); }

    /// <summary>
    /// Sets the container generator callback invoked when the recycling pool is empty.
    /// 設定容器產生器 (當回收池無可用節點時呼叫)。
    /// </summary>
    /// <param name="generator">Generator callback delegate. / 產生器回呼委派。</param>
    auto SetContainerGenerator(ContainerGenerator generator) -> void;

    /// <summary>
    /// Sets the container recycler callback invoked when a recycled container is rebound.
    /// 設定容器重用資料綁定回呼 (當節點被重用綁定新索引時呼叫)。
    /// </summary>
    /// <param name="recycler">Recycler callback delegate. / 回收綁定委派。</param>
    auto SetContainerRecycler(ContainerRecycler recycler) -> void;

    /// <summary>
    /// Updates the viewport scroll offset and visible extent, realizing visible containers.
    /// 更新當前視區可視範圍與滾動偏移量。
    /// </summary>
    /// <param name="scrollOffset">Scroll offset in pixels. / 滾動位移 (像素)。</param>
    /// <param name="viewportSize">Visible viewport extent in pixels. / 可見視區尺寸 (像素)。</param>
    auto UpdateViewport(float scrollOffset, float viewportSize) -> void;

    /// <summary>
    /// Gets the number of idle containers currently held in the recycling pool.
    /// 取得當前回收池中閒置之容器數量。
    /// </summary>
    /// <returns>Recycled pool count. / 回收池容器數。</returns>
    COMPAT_NODISCARD auto GetRecycledContainerCount() const noexcept -> std::size_t { return m_recycledPool.size(); }

    /// <summary>
    /// Gets the recycled pool count (convenience alias for GetRecycledContainerCount).
    /// 取得回收池中閒置之容器數量 (GetRecycledContainerCount 便捷別名)。
    /// </summary>
    /// <returns>Recycled pool count. / 回收池容器數。</returns>
    COMPAT_NODISCARD auto GetRecycledPoolCount() const noexcept -> std::size_t { return GetRecycledContainerCount(); }

    /// <summary>
    /// Gets the number of active containers currently realized inside the viewport.
    /// 取得當前視區內活躍掛載之容器數量。
    /// </summary>
    /// <returns>Active container count. / 活躍容器數。</returns>
    COMPAT_NODISCARD auto GetActiveContainerCount() const noexcept -> std::size_t { return m_activeContainers.size(); }

    /// <summary>
    /// Gets the first visible item index in the current viewport.
    /// 取得當前視區內第一個可見項目的索引。
    /// </summary>
    /// <returns>First visible index. / 第一個可見索引值。</returns>
    COMPAT_NODISCARD auto GetFirstVisibleIndex() const noexcept -> std::size_t { return m_firstVisibleIndex; }

    /// <summary>
    /// Gets the last visible item index in the current viewport.
    /// 取得當前視區內最後一個可見項目的索引。
    /// </summary>
    /// <returns>Last visible index. / 最後一個可見索引值。</returns>
    COMPAT_NODISCARD auto GetLastVisibleIndex() const noexcept -> std::size_t { return m_lastVisibleIndex; }

    /// <summary>
    /// Gets the total virtual extent across all items.
    /// 取得總延伸長度 (Extent)。
    /// </summary>
    /// <returns>Total extent in pixels. / 總長度像素值。</returns>
    COMPAT_NODISCARD auto GetTotalExtent() const noexcept -> float {
        return static_cast<float>(m_itemCount) * m_itemExtent;
    }

    /// <summary>
    /// Clears all realized containers and the recycling pool.
    /// 重設並清空所有容器與回收池快取。
    /// </summary>
    auto ResetContainers() -> void;

    /// <summary>
    /// Clears all realized containers and the recycling pool (alias for ResetContainers).
    /// 清空回收池與活躍容器 (ResetContainers 便捷別名)。
    /// </summary>
    auto ClearPool() -> void { ResetContainers(); }

protected:
    /// <summary>
    /// Measures active realized containers and reports total virtual extent.
    /// 排版度量階段。
    /// </summary>
    /// <param name="availableSize">Available layout size. / 可用尺寸。</param>
    /// <returns>Desired container size. / 容器期望尺寸。</returns>
    auto MeasureOverride(core::Size availableSize) -> core::Size override;

    /// <summary>
    /// Arranges active realized containers at their virtualized coordinates.
    /// 排版排列階段。
    /// </summary>
    /// <param name="finalSize">Final allocated size. / 實際分配尺寸。</param>
    auto ArrangeOverride(core::Size finalSize) -> void override;

private:
    /// <summary>
    /// Reconciles active containers with the current visible viewport range.
    /// 同步活躍容器與當前視區可見範圍。
    /// </summary>
    auto RealizeContainers() -> void;

    // Stacking orientation / 排列方向
    Orientation m_orientation = Orientation::Vertical;
    // Total number of virtual items / 虛擬項目總數
    std::size_t m_itemCount = 0;
    // Fixed item extent in pixels / 單一項目固定長度像素
    float       m_itemExtent = 24.0f;
    // Current viewport scroll offset / 當前滾動偏移
    float       m_scrollOffset = 0.0f;
    // Current viewport size / 當前視區尺寸
    float       m_viewportSize = 0.0f;
    // First realized item index / 第一個實現項目索引
    std::size_t m_firstVisibleIndex = 0;
    // Last realized item index / 最後一個實現項目索引
    std::size_t m_lastVisibleIndex = 0;

    // Callback creating new item containers / 新容器產生器回呼
    ContainerGenerator m_generator;
    // Callback rebinding recycled containers / 容器回收重綁定回呼
    ContainerRecycler  m_recycler;

    // Pool of idle recycled containers / 閒置回收容器池
    std::vector<std::shared_ptr<core::UIElement>> m_recycledPool;
    // Map from item index to active realized container / 項目索引至活躍容器映射表
    std::unordered_map<std::size_t, std::shared_ptr<core::UIElement>> m_activeContainers;
};

} // namespace layout
} // namespace cppui
