// filepath: src/controls/Separator.cpp
/**
 * @file Separator.cpp
 * @brief Implementation of the Separator divider control.
 *        分隔線控制項實作。
 */

#include "ui/controls/Separator.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/theme/Theme.hpp"
#include <stdexcept>

namespace cppui {
namespace controls {

Separator::Separator() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    m_lineColor = theme.Colors().controlBorder;
    SetFocusable(false);
    SetTabStop(false);
    SetMargin(core::Thickness(0.0f, 4.0f, 0.0f, 4.0f));
}

Separator::Separator(const layout::Orientation orientation) : Separator() {
    m_orientation = orientation;
    if (orientation == layout::Orientation::Vertical) {
        SetMargin(core::Thickness(4.0f, 0.0f, 4.0f, 0.0f));
    }
}

auto Separator::SetOrientation(const layout::Orientation orientation) -> void {
    if (m_orientation != orientation) {
        m_orientation = orientation;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto Separator::SetThickness(const float thickness) -> void {
    if (thickness < 0.0f) {
        throw std::invalid_argument("Separator::SetThickness: thickness cannot be negative.");
    }
    if (m_thickness != thickness) {
        m_thickness = thickness;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto Separator::SetLineColor(const core::Color color) -> void {
    m_lineColor = color;
    m_hasExplicitLineColor = true;
    InvalidateVisual();
}

auto Separator::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    if (m_orientation == layout::Orientation::Horizontal) {
        return core::Size(0.0f, m_thickness);
    }
    return core::Size(m_thickness, 0.0f);
}

auto Separator::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    const core::Color drawColor = m_hasExplicitLineColor
        ? m_lineColor
        : theme::ThemeManager::Get().GetCurrentTheme().Colors().controlBorder;

    if (m_orientation == layout::Orientation::Horizontal) {
        const float y = bounds.y + (bounds.height - m_thickness) * 0.5f;
        dc.DrawRectangle(core::Rect(bounds.x, y, bounds.width, m_thickness), drawColor);
    } else {
        const float x = bounds.x + (bounds.width - m_thickness) * 0.5f;
        dc.DrawRectangle(core::Rect(x, bounds.y, m_thickness, bounds.height), drawColor);
    }
}

} // namespace controls
} // namespace cppui
