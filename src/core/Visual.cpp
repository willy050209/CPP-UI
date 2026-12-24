// filepath: src/core/Visual.cpp
/**
 * @file Visual.cpp
 * @brief Implementation of the Visual node class providing visual tree management,
 *        tail-recursive coordinate transformations, reverse Z-order hit testing, and rendering.
 *        Visual 節點類別實作檔，提供視覺樹階層管理、尾遞迴座標系轉換、反向 Z 軸命中測試與遞迴渲染。
 */

#include "ui/core/Visual.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace core {

namespace {

/// <summary>
/// Finds a child iterator in a visual children vector matching the given raw pointer.
/// 在視覺子節點向量中依原始指標搜尋對應的疊代器。
/// </summary>
/// <param name="children">Vector of child shared pointers. / 子節點智慧指標向量。</param>
/// <param name="target">Raw pointer to match. / 欲比對之原始指標。</param>
/// <returns>Iterator to the matching element, or children.end(). / 指向符合項目之疊代器，或 children.end()。</returns>
COMPAT_NODISCARD auto FindChildByRawPtr(
    std::vector<std::shared_ptr<Visual>>& children,
    const Visual* const target
) noexcept -> std::vector<std::shared_ptr<Visual>>::iterator {
    return compat::ranges::find_if(children, [target](const std::shared_ptr<Visual>& item) noexcept -> bool {
        return item.get() == target;
    });
}

/// <summary>
/// Tail-recursively accumulates local offsets from node up to ancestor (or root if nullptr).
/// 使用累加器模式進行尾遞迴，將座標由 node 向上累加至指定 ancestor (若為 nullptr 則至根節點)。
/// </summary>
/// <param name="node">Current visual node being climbed. / 目前爬升中之視覺節點。</param>
/// <param name="ancestor">Stop ancestor pointer, or nullptr for root. / 目標祖先節點指標，或 nullptr 表示根節點。</param>
/// <param name="acc">Accumulated coordinate point. / 累加座標點。</param>
/// <returns>Accumulated point in the target coordinate space. / 目標座標空間中之累加座標點。</returns>
COMPAT_NODISCARD auto AccumulateAncestorOffset(
    const Visual* const node,
    const Visual* const ancestor,
    const Point acc
) noexcept -> Point {
    // Base case: reached root or target ancestor / 基準條件：已到達根節點或目標祖先節點
    if (node == nullptr || node == ancestor) {
        return acc;
    }
    const Point offset = node->GetVisualOffset();
    // Tail call with updated accumulator / 以更新後累加器執行尾遞迴呼叫
    return AccumulateAncestorOffset(
        node->GetVisualParent(),
        ancestor,
        Point(acc.x + offset.x, acc.y + offset.y)
    );
}

} // namespace

Visual::~Visual() {
    for (const auto& child : m_visualChildren) {
        if (child && child->m_visualParent == this) {
            child->m_visualParent = nullptr;
        }
    }
}

auto Visual::GetVisualChild(const std::size_t index) const -> Visual* {
    if (index >= m_visualChildren.size()) {
        return nullptr;
    }
    return m_visualChildren[index].get();
}

auto Visual::AddVisualChild(std::shared_ptr<Visual> child) -> void {
    if (!child || child.get() == this) {
        return;
    }

    // Detach from previous parent if already parented elsewhere
    // 若子節點已有其他父節點，先解綁
    if (child->m_visualParent != nullptr && child->m_visualParent != this) {
        auto* const oldParent = child->m_visualParent;
        const auto it = FindChildByRawPtr(oldParent->m_visualChildren, child.get());
        if (it != oldParent->m_visualChildren.end()) {
            oldParent->m_visualChildren.erase(it);
        }
    }

    child->SetVisualParent(this);
    m_visualChildren.push_back(std::move(child));
}

auto Visual::RemoveVisualChild(const std::shared_ptr<Visual>& child) -> void {
    if (!child) {
        return;
    }
    RemoveVisualChild(child.get());
}

auto Visual::RemoveVisualChild(Visual* const child) -> void {
    if (child == nullptr) {
        return;
    }

    const auto it = FindChildByRawPtr(m_visualChildren, child);
    if (it != m_visualChildren.end()) {
        (*it)->SetVisualParent(nullptr);
        m_visualChildren.erase(it);
    }
}

auto Visual::ClearVisualChildren() -> void {
    compat::ranges::for_each(m_visualChildren, [](const std::shared_ptr<Visual>& child) noexcept -> void {
        if (child) {
            child->SetVisualParent(nullptr);
        }
    });
    m_visualChildren.clear();
}

auto Visual::BringVisualChildToFront(Visual* const child) -> void {
    if (child == nullptr) {
        throw std::invalid_argument("Visual::BringVisualChildToFront: child cannot be nullptr");
    }

    const auto it = FindChildByRawPtr(m_visualChildren, child);
    if (it != m_visualChildren.end() && std::next(it) != m_visualChildren.end()) {
        // Rotate target element to the end (topmost Z-order) in-place
        // 原地旋轉將目標子節點移至清單尾端（最上層 Z-Order）
        std::rotate(it, std::next(it), m_visualChildren.end());
    }
}

auto Visual::SendVisualChildToBack(Visual* const child) -> void {
    if (child == nullptr) {
        throw std::invalid_argument("Visual::SendVisualChildToBack: child cannot be nullptr");
    }

    const auto it = FindChildByRawPtr(m_visualChildren, child);
    if (it != m_visualChildren.end() && it != m_visualChildren.begin()) {
        // Rotate target element to the front (bottommost Z-order) in-place
        // 原地旋轉將目標子節點移至清單開頭（最底層 Z-Order）
        std::rotate(m_visualChildren.begin(), it, std::next(it));
    }
}

auto Visual::PointToScreen(const Point clientPoint) const -> Point {
    return AccumulateAncestorOffset(this, nullptr, clientPoint);
}

auto Visual::PointToClient(const Point screenPoint) const -> Point {
    const Point rootOffset = PointToScreen(Point(0.0f, 0.0f));
    return Point(screenPoint.x - rootOffset.x, screenPoint.y - rootOffset.y);
}

auto Visual::TransformToAncestor(const Point p, const Visual* const ancestor) const -> Point {
    return AccumulateAncestorOffset(this, ancestor, p);
}

auto Visual::TransformFromAncestor(const Point p, const Visual* const ancestor) const -> Point {
    const Point originInAncestor = TransformToAncestor(Point(0.0f, 0.0f), ancestor);
    return Point(p.x - originInAncestor.x, p.y - originInAncestor.y);
}

auto Visual::HitTest(const Point localPoint) -> Visual* {
    if (!m_isVisible || m_opacity <= 0.0f) {
        return nullptr;
    }

    // Verify whether the point falls within this node's local bounds
    // 檢查點是否落在本節點可視範圍內 (以 local bounds 判斷)
    const Rect localBounds(0.0f, 0.0f, m_visualBounds.width, m_visualBounds.height);
    if (!localBounds.Contains(localPoint)) {
        return nullptr;
    }

    // Traverse visible children in reverse Z-order to hit topmost elements first (zero range-adaptor overhead)
    // 反向 Z-Order 直接索引遍歷最上層的可見子元件（零視圖配接器開銷）
    for (std::size_t i = m_visualChildren.size(); i > 0; --i) {
        const auto& child = m_visualChildren[i - 1];
        if (!child || !child->IsVisible()) {
            continue;
        }
        const Point childLocal(
            localPoint.x - child->m_visualOffset.x,
            localPoint.y - child->m_visualOffset.y
        );
        if (auto* const hit = child->HitTest(childLocal)) {
            return hit;
        }
    }

    return this;
}

auto Visual::Render(rendering::DrawingContext& dc) -> void {
    if (!m_isVisible || m_opacity <= 0.0f) {
        return;
    }

    // Push local coordinate offset for this node
    // 壓入本節點的局部相對坐標偏移
    dc.PushOffset(m_visualOffset);

    const bool hasOpacity = (m_opacity < 1.0f);
    if (hasOpacity) {
        dc.PushOpacity(m_opacity);
    }

    if (m_clipToBounds) {
        dc.PushClip(Rect(0.0f, 0.0f, m_visualBounds.width, m_visualBounds.height));
    }

    // Invoke virtual render hook / 呼叫虛擬繪圖自訂點
    OnRender(dc);

    // Direct linear iteration over visible child nodes on rendering hot path
    // 渲染熱路徑直接線性走訪可見子節點
    for (const auto& child : m_visualChildren) {
        if (child && child->IsVisible()) {
            child->Render(dc);
        }
    }

    // Invoke post-render hook for foreground adorners and overlay scrollbars
    // 呼叫後置繪製自訂點（如前景裝飾、浮動卷軸等）
    OnPostRender(dc);

    if (m_clipToBounds) {
        dc.PopClip();
    }

    if (hasOpacity) {
        dc.PopOpacity();
    }

    // Pop local coordinate offset / 彈出本節點的局部坐標偏移
    dc.PopOffset();
}

} // namespace core
} // namespace cppui
