// filepath: src/controls/OverlayLayer.cpp
/**
 * @file OverlayLayer.cpp
 * @brief Implementation of the OverlayLayer floating child container supporting click-through hit-testing and ancestor lookup.
 *        OverlayLayer 懸浮容器實作檔，支援點擊穿透命中測試與視覺樹祖先鏈搜尋。
 */

#include "ui/controls/OverlayLayer.hpp"
#include "compat/Compat.hpp"
#include "ui/app/Form.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Tail-recursive helper traversing visual ancestors to locate an OverlayLayer or Form's OverlayLayer.
/// 尾遞迴輔助函式：沿視覺祖先鏈向上尋找 OverlayLayer 或 Form 所屬之 OverlayLayer。
/// </summary>
/// <param name="current">Current visual node in traversal. / 當前走訪之視覺節點。</param>
/// <returns>Found OverlayLayer pointer, or nullptr. / 找到之 OverlayLayer 指標，或 nullptr。</returns>
COMPAT_NODISCARD auto FindOverlayLayerInAncestors(core::Visual* const current) -> OverlayLayer* {
    if (current == nullptr) {
        return nullptr;
    }
    if (auto* const overlay = dynamic_cast<OverlayLayer*>(current)) {
        return overlay;
    }
    if (auto* const form = dynamic_cast<app::Form*>(current)) {
        return form->GetOverlayLayer();
    }
    return FindOverlayLayerInAncestors(current->GetVisualParent());
}

} // namespace

OverlayLayer::OverlayLayer() {
    SetHitTestVisible(true);
}

OverlayLayer::~OverlayLayer() {
    m_isDestroying = true;
    ClearChildren();
}

auto OverlayLayer::AddFloatingElement(std::shared_ptr<core::UIElement> element) -> void {
    if (!element) {
        throw std::invalid_argument("OverlayLayer::AddFloatingElement: element cannot be nullptr.");
    }
    AddChild(std::move(element));
}

auto OverlayLayer::RemoveFloatingElement(const std::shared_ptr<core::UIElement>& element) -> void {
    if (!element) {
        throw std::invalid_argument("OverlayLayer::RemoveFloatingElement: element cannot be nullptr.");
    }
    RemoveChild(element);
}

auto OverlayLayer::RemoveFloatingElement(core::UIElement* const element) -> void {
    if (element == nullptr) {
        throw std::invalid_argument("OverlayLayer::RemoveFloatingElement: element cannot be nullptr.");
    }
    if (m_isDestroying) {
        return;
    }
    RemoveChild(element);
}

auto OverlayLayer::GetFloatingElementCount() const noexcept -> std::size_t {
    return GetChildrenCount();
}

auto OverlayLayer::HitTest(const core::Point localPoint) -> core::Visual* {
    if (!m_isVisible || m_opacity <= 0.0f) {
        return nullptr;
    }

    const core::Rect localBounds(0.0f, 0.0f, m_visualBounds.width, m_visualBounds.height);
    if (!localBounds.Contains(localPoint)) {
        return nullptr;
    }

    // Test top-most floating children first in reverse Z-order
    // 依反向 Z-Order 優先測試最上層浮動子元件
    for (const auto& child : m_children | compat::views::reverse) {
        if (!child || !child->IsVisible()) {
            continue;
        }

        const core::Point childLocal(
            localPoint.x - child->GetVisualOffset().x,
            localPoint.y - child->GetVisualOffset().y
        );
        core::Visual* const hit = child->HitTest(childLocal);
        if (hit != nullptr) {
            return hit;
        }
    }

    // Return nullptr if no floating child was hit to allow click-through to underlying content
    // 若未命中任何浮動子元件，回傳 nullptr 以穿透至下方底層內容
    return nullptr;
}

auto OverlayLayer::GetOverlayLayer(core::UIElement* const element) -> OverlayLayer* {
    return FindOverlayLayerInAncestors(element);
}

auto OverlayLayer::MeasureOverride(const core::Size availableSize) -> core::Size {
    for (const auto& child : m_children) {
        if (child && child->IsVisible()) {
            child->Measure(availableSize);
        }
    }
    return availableSize;
}

auto OverlayLayer::ArrangeOverride([[maybe_unused]] const core::Size finalSize) -> void {
    for (const auto& child : m_children) {
        if (child && child->IsVisible()) {
            const core::Size desired = child->GetDesiredSize();
            child->Arrange(core::Rect(child->GetVisualOffset(), desired));
        }
    }
}

} // namespace controls
} // namespace cppui
