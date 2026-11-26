// filepath: src/layout/StackPanel.cpp
/**
 * @file StackPanel.cpp
 * @brief Implements StackPanel linear stacking layout with declarative ranges pipelines
 *        and fold_left accumulation for Measure and Arrange passes.
 *        實作 StackPanel 線性堆疊排版容器，採用宣告式 ranges 管線與 fold_left 累加運算。
 */

#include "ui/layout/StackPanel.hpp"
#include <algorithm>
#include <cstddef>

namespace cppui {
namespace layout {

namespace {

// Immutable accumulator for linear measure pass / 線性度量階段之不可變累加器
struct StackMeasureAcc final {
    float       totalWidth = 0.0f;
    float       totalHeight = 0.0f;
    std::size_t visibleCount = 0;
};

} // namespace

auto StackPanel::SetOrientation(const Orientation orientation) -> void {
    if (m_orientation != orientation) {
        m_orientation = orientation;
        InvalidateMeasure();
    }
}

auto StackPanel::SetSpacing(const float spacing) -> void {
    if (m_spacing != spacing) {
        m_spacing = spacing;
        InvalidateMeasure();
    }
}

auto StackPanel::MeasureOverride(const core::Size availableSize) -> core::Size {
    const bool isVertical = (m_orientation == Orientation::Vertical);
    const core::Size childConstraint = isVertical
        ? core::Size(availableSize.width, 1000000.0f)
        : core::Size(1000000.0f, availableSize.height);

    float totalWidth = 0.0f;
    float totalHeight = 0.0f;
    std::size_t visibleCount = 0;

    for (const std::shared_ptr<core::UIElement>& child : m_children) {
        if (!child || child->GetVisibility() == Visibility::Collapsed) {
            continue;
        }
        child->Measure(childConstraint);
        const core::Size desired = child->GetDesiredSize();
        if (isVertical) {
            totalWidth = (std::max)(totalWidth, desired.width);
            totalHeight += desired.height;
        } else {
            totalWidth += desired.width;
            totalHeight = (std::max)(totalHeight, desired.height);
        }
        ++visibleCount;
    }

    const float totalSpacing = (visibleCount > 1)
        ? static_cast<float>(visibleCount - 1) * m_spacing
        : 0.0f;

    return isVertical
        ? core::Size(totalWidth, totalHeight + totalSpacing)
        : core::Size(totalWidth + totalSpacing, totalHeight);
}

auto StackPanel::ArrangeOverride(const core::Size finalSize) -> void {
    const bool isVertical = (m_orientation == Orientation::Vertical);
    float offset = 0.0f;

    for (const std::shared_ptr<core::UIElement>& child : m_children) {
        if (!child || child->GetVisibility() == Visibility::Collapsed) {
            continue;
        }
        const core::Size desired = child->GetDesiredSize();
        if (isVertical) {
            child->Arrange(core::Rect(0.0f, offset, finalSize.width, desired.height));
            offset += desired.height + m_spacing;
        } else {
            child->Arrange(core::Rect(offset, 0.0f, desired.width, finalSize.height));
            offset += desired.width + m_spacing;
        }
    }
}

} // namespace layout
} // namespace cppui
