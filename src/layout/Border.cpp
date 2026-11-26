// filepath: src/layout/Border.cpp
/**
 * @file Border.cpp
 * @brief Implements Border measurement, arrangement, and background/border rendering
 *        with declarative edge stroke iteration.
 *        實作 Border 尺寸度量、排版排列以及背景與邊框繪製。
 */

#include "ui/layout/Border.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace layout {

namespace {

// Edge line segment descriptor for border rendering / 邊框線段描述結構
struct EdgeLineSpec final {
    core::Point start;
    core::Point end;
    float       thickness;
};

// Pure helper rendering non-zero border edges / 繪製寬度大於零之邊框線段的輔助函式
static auto DrawBorderEdges(
    rendering::DrawingContext& dc,
    const core::Rect& localRect,
    const core::Color borderBrush,
    const core::Thickness& borderThickness
) -> void {
    const std::array<EdgeLineSpec, 4> edges = {{
        { core::Point(localRect.x, localRect.y),         core::Point(localRect.Right(), localRect.y),        borderThickness.top },
        { core::Point(localRect.x, localRect.Bottom()),  core::Point(localRect.Right(), localRect.Bottom()), borderThickness.bottom },
        { core::Point(localRect.x, localRect.y),         core::Point(localRect.x, localRect.Bottom()),       borderThickness.left },
        { core::Point(localRect.Right(), localRect.y),   core::Point(localRect.Right(), localRect.Bottom()), borderThickness.right }
    }};

    auto activeEdges = edges | compat::views::filter([](const EdgeLineSpec& edge) noexcept -> bool {
        return edge.thickness > 0.0f;
    });
    compat::ranges::for_each(activeEdges, [&dc, borderBrush](const EdgeLineSpec& edge) -> void {
        dc.DrawLine(edge.start, edge.end, borderBrush, edge.thickness);
    });
}

} // namespace

auto Border::SetChild(std::shared_ptr<core::UIElement> child) -> void {
    if (!child) {
        throw std::invalid_argument("Border::SetChild: child cannot be null.");
    }
    if (m_child == child) {
        return;
    }

    if (m_child) {
        RemoveVisualChild(m_child);
    }

    m_child = std::move(child);
    AddVisualChild(m_child);
    InvalidateMeasure();
}

auto Border::SetBackground(const core::Color background) -> void {
    if (m_background != background) {
        m_background = background;
        InvalidateVisual();
    }
}

auto Border::SetBorderBrush(const core::Color borderBrush) -> void {
    if (m_borderBrush != borderBrush) {
        m_borderBrush = borderBrush;
        InvalidateVisual();
    }
}

auto Border::SetBorderThickness(const core::Thickness& thickness) -> void {
    if (m_borderThickness != thickness) {
        m_borderThickness = thickness;
        InvalidateMeasure();
    }
}

auto Border::SetPadding(const core::Thickness& padding) -> void {
    if (m_padding != padding) {
        m_padding = padding;
        InvalidateMeasure();
    }
}

auto Border::SetCornerRadius(const float cornerRadius) -> void {
    if (m_cornerRadius != cornerRadius) {
        m_cornerRadius = cornerRadius;
        InvalidateVisual();
    }
}

auto Border::MeasureOverride(const core::Size availableSize) -> core::Size {
    const float borderAndPaddingW = m_borderThickness.Horizontal() + m_padding.Horizontal();
    const float borderAndPaddingH = m_borderThickness.Vertical() + m_padding.Vertical();

    if (!m_child || m_child->GetVisibility() == Visibility::Collapsed) {
        return core::Size(borderAndPaddingW, borderAndPaddingH);
    }

    const core::Size innerAvailable(
        (std::max)(0.0f, availableSize.width - borderAndPaddingW),
        (std::max)(0.0f, availableSize.height - borderAndPaddingH)
    );

    m_child->Measure(innerAvailable);
    const core::Size childDesired = m_child->GetDesiredSize();

    return core::Size(childDesired.width + borderAndPaddingW, childDesired.height + borderAndPaddingH);
}

auto Border::ArrangeOverride(const core::Size finalSize) -> void {
    if (!m_child || m_child->GetVisibility() == Visibility::Collapsed) {
        return;
    }

    const float innerX = m_borderThickness.left + m_padding.left;
    const float innerY = m_borderThickness.top + m_padding.top;
    const float innerW = (std::max)(0.0f, finalSize.width - (m_borderThickness.Horizontal() + m_padding.Horizontal()));
    const float innerH = (std::max)(0.0f, finalSize.height - (m_borderThickness.Vertical() + m_padding.Vertical()));

    m_child->Arrange(core::Rect(innerX, innerY, innerW, innerH));
}

auto Border::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect localRect(0.0f, 0.0f, m_renderBounds.width, m_renderBounds.height);
    if (localRect.IsEmpty()) {
        return;
    }

    // 1. Render background fill / 繪製背景填色
    if (m_background.a > 0) {
        if (m_cornerRadius > 0.5f) {
            dc.DrawRoundedRectangle(localRect, m_cornerRadius, m_background);
        } else {
            dc.DrawRectangle(localRect, m_background);
        }
    }

    // 2. Render border edge strokes / 繪製外邊框線條
    if (m_borderBrush.a > 0) {
        DrawBorderEdges(dc, localRect, m_borderBrush, m_borderThickness);
    }
}

} // namespace layout
} // namespace cppui
