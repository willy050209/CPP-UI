// filepath: include/ui/core/Visual.hpp
/**
 * @file Visual.hpp
 * @brief Lightweight base node class of the visual tree responsible for parent-child hierarchy,
 *        coordinate offsets, opacity, clipping, hit testing, and recursive rendering.
 *        視覺樹最輕量節點基底類別，負責親緣階層維護、座標位移、透明度、命中測試與遞迴渲染。
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/rendering/DrawingContext.hpp"

namespace cppui {
namespace core {

/// <summary>
/// Lightweight base node class for the visual tree (Visual).
/// Manages parent-child hierarchy, local coordinate offset (VisualOffset),
/// opacity, clipping, hit testing, and the recursive rendering pass.
/// 視覺樹最輕量節點基底類別 (Visual)，負責親緣階層維護、局部座標位移 (VisualOffset)、
/// 透明度、裁剪與遞迴渲染通道。
/// </summary>
class Visual : public std::enable_shared_from_this<Visual> {
public:
    /// <summary>
    /// Default constructor.
    /// 預設建構子。
    /// </summary>
    Visual() = default;

    /// <summary>
    /// Virtual destructor that clears visual parent back-pointers on direct children.
    /// 虛擬解構子，於釋放前清除直屬子節點對本節點之父節點反向指標。
    /// </summary>
    virtual ~Visual();

    // Non-copyable, movable / 禁止拷貝，支援移動
    Visual(const Visual&) = delete;
    auto operator=(const Visual&) -> Visual& = delete;
    Visual(Visual&&) noexcept = default;
    auto operator=(Visual&&) noexcept -> Visual& = default;

    // --- Parent-Child Hierarchy / 親緣關係 ---

    /// <summary>
    /// Gets the visual parent node pointer.
    /// 取得視覺樹父節點指標。
    /// </summary>
    /// <returns>Parent node pointer, or nullptr if none. / 父節點指標，若無則為 nullptr。</returns>
    COMPAT_NODISCARD auto GetVisualParent() const noexcept -> Visual* { return m_visualParent; }

    /// <summary>
    /// Gets the number of visual child nodes.
    /// 取得視覺子節點數量。
    /// </summary>
    /// <returns>Child node count. / 子節點數量。</returns>
    COMPAT_NODISCARD auto GetVisualChildrenCount() const noexcept -> std::size_t { return m_visualChildren.size(); }

    /// <summary>
    /// Gets a visual child node pointer by index.
    /// 依索引取得視覺子節點指標。
    /// </summary>
    /// <param name="index">Zero-based child index. / 子節點索引。</param>
    /// <returns>Child node pointer, or nullptr if out of bounds. / 子節點指標，若越界回傳 nullptr。</returns>
    COMPAT_NODISCARD auto GetVisualChild(std::size_t index) const -> Visual*;

    /// <summary>
    /// Adds a visual child node to this parent.
    /// 加入視覺子節點。
    /// </summary>
    /// <param name="child">Child smart pointer (ignored if null or self). / 子節點智慧指標，不可為空。</param>
    auto AddVisualChild(std::shared_ptr<Visual> child) -> void;

    /// <summary>
    /// Removes the specified visual child node by shared_ptr.
    /// 移除指定之視覺子節點。
    /// </summary>
    /// <param name="child">Child smart pointer to remove. / 欲移除之子節點智慧指標。</param>
    auto RemoveVisualChild(const std::shared_ptr<Visual>& child) -> void;

    /// <summary>
    /// Removes the specified visual child node by raw pointer (destructor-safe).
    /// 依原始指標移除指定之視覺子節點 (解構安全)。
    /// </summary>
    /// <param name="child">Child raw pointer to remove. / 欲移除之子節點裸指標。</param>
    auto RemoveVisualChild(Visual* child) -> void;

    /// <summary>
    /// Removes and detaches all visual child nodes.
    /// 清除所有視覺子節點。
    /// </summary>
    auto ClearVisualChildren() -> void;

    /// <summary>
    /// Moves the specified child visual node to the end of the list (frontmost Z-order).
    /// 將指定之子視覺節點移至清單最末端 (最上層/前景)。
    /// </summary>
    /// <param name="child">Child raw pointer; must not be nullptr. / 子節點原始指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown if child is nullptr. / 若 child 為 nullptr 則擲出。</exception>
    auto BringVisualChildToFront(Visual* child) -> void;

    /// <summary>
    /// Moves the specified child visual node to the start of the list (backmost Z-order).
    /// 將指定之子視覺節點移至清單開頭 (最底層/背景)。
    /// </summary>
    /// <param name="child">Child raw pointer; must not be nullptr. / 子節點原始指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown if child is nullptr. / 若 child 為 nullptr 則擲出。</exception>
    auto SendVisualChildToBack(Visual* child) -> void;

    // --- Geometry and Transform Properties / 幾何與變換屬性 ---

    /// <summary>
    /// Gets the local coordinate offset relative to the parent (VisualOffset).
    /// 取得局部座標位移 (VisualOffset)。
    /// </summary>
    /// <returns>Offset vector point. / 座標位移向量。</returns>
    COMPAT_NODISCARD auto GetVisualOffset() const noexcept -> Point { return m_visualOffset; }

    /// <summary>
    /// Sets the local coordinate offset relative to the parent.
    /// 設定局部座標位移。
    /// </summary>
    /// <param name="offset">Offset vector point. / 座標位移向量。</param>
    auto SetVisualOffset(Point offset) noexcept -> void { m_visualOffset = offset; }

    /// <summary>
    /// Gets the node's visual bounding rectangle.
    /// 取得節點視覺邊界矩形。
    /// </summary>
    /// <returns>Bounding rectangle. / 邊界矩形。</returns>
    COMPAT_NODISCARD auto GetVisualBounds() const noexcept -> Rect { return m_visualBounds; }

    /// <summary>
    /// Sets the node's visual bounding rectangle.
    /// 設定節點視覺邊界矩形。
    /// </summary>
    /// <param name="bounds">Bounding rectangle. / 邊界矩形。</param>
    auto SetVisualBounds(const Rect& bounds) noexcept -> void { m_visualBounds = bounds; }

    /// <summary>
    /// Gets the node opacity (0.0f - 1.0f).
    /// 取得節點不透明度 (0.0f - 1.0f)。
    /// </summary>
    /// <returns>Opacity value. / 不透明度值。</returns>
    COMPAT_NODISCARD auto GetOpacity() const noexcept -> float { return m_opacity; }

    /// <summary>
    /// Sets the node opacity (automatically clamped to [0.0f, 1.0f]).
    /// 設定節點不透明度 (內部將自動限制於 [0.0, 1.0])。
    /// </summary>
    /// <param name="opacity">Opacity value. / 不透明度值。</param>
    auto SetOpacity(float opacity) noexcept -> void { m_opacity = compat::clamp(opacity, 0.0f, 1.0f); }

    /// <summary>
    /// Checks whether the node is visible.
    /// 檢查節點是否可見。
    /// </summary>
    /// <returns>True if visible; false if hidden. / 若可見回傳 true，隱藏回傳 false。</returns>
    COMPAT_NODISCARD auto IsVisible() const noexcept -> bool { return m_isVisible; }

    /// <summary>
    /// Sets whether the node is visible.
    /// 設定節點是否可見。
    /// </summary>
    /// <param name="visible">Visibility flag. / 是否可見。</param>
    auto SetVisible(bool visible) noexcept -> void { m_isVisible = visible; }

    /// <summary>
    /// Gets whether rendering is clipped to the visual bounds rectangle.
    /// 取得是否裁剪至邊界矩形內。
    /// </summary>
    /// <returns>True if clipping is enabled. / 若啟用邊界裁剪傳回 true。</returns>
    COMPAT_NODISCARD auto GetClipToBounds() const noexcept -> bool { return m_clipToBounds; }

    /// <summary>
    /// Sets whether rendering is clipped to the visual bounds rectangle.
    /// 設定是否裁剪至邊界矩形內。
    /// </summary>
    /// <param name="clip">True to enable bounds clipping. / 是否啟用邊界裁剪。</param>
    auto SetClipToBounds(bool clip) noexcept -> void { m_clipToBounds = clip; }

    // --- Coordinate System Transformations / 座標系變換 ---

    /// <summary>
    /// Converts a screen/root-global coordinate point into this node's local coordinate space.
    /// 將螢幕/全域座標轉換為本節點之局部使用者座標。
    /// </summary>
    /// <param name="screenPoint">Global coordinate point. / 全域座標點。</param>
    /// <returns>Local coordinate point. / 局部座標點。</returns>
    COMPAT_NODISCARD auto PointToClient(Point screenPoint) const -> Point;

    /// <summary>
    /// Converts a local client coordinate point on this node into screen/root-global coordinates.
    /// 將本節點局部座標轉換為螢幕/全域座標。
    /// </summary>
    /// <param name="clientPoint">Local coordinate point. / 局部座標點。</param>
    /// <returns>Global coordinate point. / 全域座標點。</returns>
    COMPAT_NODISCARD auto PointToScreen(Point clientPoint) const -> Point;

    /// <summary>
    /// Transforms a point from this node's local space to the specified ancestor's coordinate space.
    /// 將座標由本節點轉換至指定之祖先節點座標系。
    /// </summary>
    /// <param name="p">Point in local coordinates. / 待轉換座標點。</param>
    /// <param name="ancestor">Target ancestor node pointer (or nullptr for root). / 目標祖先節點指標。</param>
    /// <returns>Point in ancestor coordinates. / 祖先座標系點。</returns>
    COMPAT_NODISCARD auto TransformToAncestor(Point p, const Visual* ancestor) const -> Point;

    /// <summary>
    /// Transforms a point from the specified ancestor's coordinate space to this node's local space.
    /// 將指定祖先節點座標系下的座標轉換至本節點局部座標系。
    /// </summary>
    /// <param name="p">Point in ancestor coordinates. / 祖先座標系點。</param>
    /// <param name="ancestor">Source ancestor node pointer (or nullptr for root). / 目標祖先節點指標。</param>
    /// <returns>Point in local coordinates. / 局部座標系點。</returns>
    COMPAT_NODISCARD auto TransformFromAncestor(Point p, const Visual* ancestor) const -> Point;

    // --- Hit Testing / 命中測試 ---

    /// <summary>
    /// Performs hierarchical hit testing in local coordinates, searching top-most children first.
    /// 依據局部座標執行階層命中測試，由上而下探查最深層之視覺節點。
    /// </summary>
    /// <param name="localPoint">Local hit-test point. / 局部命中點。</param>
    /// <returns>Hit Visual node pointer, or nullptr if missed. / 命中的 Visual 節點指標，未命中傳回 nullptr。</returns>
    COMPAT_NODISCARD virtual auto HitTest(Point localPoint) -> Visual*;

    // --- Rendering Pipeline / 渲染管線 ---

    /// <summary>
    /// Executes the recursive rendering pass, applying offset, opacity, clipping, and child rendering.
    /// 執行遞迴渲染管線通道，套用透明度、裁切並繪製子節點。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    auto Render(rendering::DrawingContext& dc) -> void;

    /// <summary>
    /// Virtual custom render hook for derived nodes to draw vector graphics.
    /// 虛擬自訂繪製掛鉤，供衍生節點覆寫自訂外觀向量繪製。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    virtual auto OnRender([[maybe_unused]] rendering::DrawingContext& dc) -> void {}

    /// <summary>
    /// Virtual post-render hook invoked after all child visuals finish rendering
    /// (suitable for foreground adorners, overlay scrollbars, etc.).
    /// 虛擬後置繪製掛鉤，在所有子視覺節點繪製完成後呼叫（適用於前景裝飾、浮動卷軸等）。
    /// </summary>
    /// <param name="dc">Drawing context. / 繪圖上下文。</param>
    virtual auto OnPostRender([[maybe_unused]] rendering::DrawingContext& dc) -> void {}

protected:
    /// <summary>
    /// Sets the internal visual parent pointer.
    /// 設定視覺父節點內部指標。
    /// </summary>
    /// <param name="parent">Parent node pointer. / 父節點指標。</param>
    auto SetVisualParent(Visual* parent) noexcept -> void { m_visualParent = parent; }

    // Non-owning pointer to visual parent / 指向視覺父節點之非擁有指標
    Visual*                              m_visualParent = nullptr;
    // Owned child visual nodes in Z-order / 依 Z 軸順序排列之子視覺節點集合
    std::vector<std::shared_ptr<Visual>> m_visualChildren;
    // Local offset relative to parent / 相對於父節點之局部座標位移
    Point                                m_visualOffset{ 0.0f, 0.0f };
    // Local bounding rectangle / 局部視覺邊界矩形
    Rect                                 m_visualBounds{ 0.0f, 0.0f, 0.0f, 0.0f };
    // Node opacity in [0.0f, 1.0f] / 節點不透明度 [0.0f, 1.0f]
    float                                m_opacity = 1.0f;
    // Visibility flag / 可見性旗標
    bool                                 m_isVisible = true;
    // Clipping toggle for bounds / 是否裁剪至邊界矩形
    bool                                 m_clipToBounds = false;
};

} // namespace core
} // namespace cppui
