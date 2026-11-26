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

    auto visibleChildren = m_children | compat::views::filter(
        [](const std::shared_ptr<core::UIElement>& child) noexcept -> bool {
            return child != nullptr && child->GetVisibility() != Visibility::Collapsed;
        }
    );

    // Measure visible children and fold desired dimensions declaratively / 度量可見子元件並宣告式摺疊尺寸
    const StackMeasureAcc measured = compat::ranges::fold_left(
        visibleChildren,
        StackMeasureAcc{},
        [isVertical, &childConstraint](const StackMeasureAcc acc, const std::shared_ptr<core::UIElement>& child) -> StackMeasureAcc {
            child->Measure(childConstraint);
            const core::Size desired = child->GetDesiredSize();
            if (isVertical) {
                return StackMeasureAcc{
                    (std::max)(acc.totalWidth, desired.width),
                    acc.totalHeight + desired.height,
                    acc.visibleCount + 1
                };
            }
            return StackMeasureAcc{
                acc.totalWidth + desired.width,
                (std::max)(acc.totalHeight, desired.height),
                acc.visibleCount + 1
            };
        }
    );

    const float totalSpacing = (measured.visibleCount > 1)
        ? static_cast<float>(measured.visibleCount - 1) * m_spacing
        : 0.0f;

    return isVertical
        ? core::Size(measured.totalWidth, measured.totalHeight + totalSpacing)
        : core::Size(measured.totalWidth + totalSpacing, measured.totalHeight);
}

auto StackPanel::ArrangeOverride(const core::Size finalSize) -> void {
    const bool isVertical = (m_orientation == Orientation::Vertical);
    auto visibleChildren = m_children | compat::views::filter(
        [](const std::shared_ptr<core::UIElement>& child) noexcept -> bool {
            return child != nullptr && child->GetVisibility() != Visibility::Collapsed;
        }
    );

    // Thread main-axis offset through fold_left across visible children / 透過 fold_left 傳遞主軸位移排列子元件
    const float finalOffset = compat::ranges::fold_left(
        visibleChildren,
        0.0f,
        [this, isVertical, &finalSize](const float offset, const std::shared_ptr<core::UIElement>& child) -> float {
            const core::Size desired = child->GetDesiredSize();
            if (isVertical) {
                child->Arrange(core::Rect(0.0f, offset, finalSize.width, desired.height));
                return offset + desired.height + m_spacing;
            }
            child->Arrange(core::Rect(offset, 0.0f, desired.width, finalSize.height));
            return offset + desired.width + m_spacing;
        }
    );
    [[maybe_unused]] const float unusedOffset = finalOffset;
}

} // namespace layout
} // namespace cppui
