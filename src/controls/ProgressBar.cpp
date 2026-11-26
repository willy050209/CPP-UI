// filepath: src/controls/ProgressBar.cpp
/**
 * @file ProgressBar.cpp
 * @brief Implementation of the ProgressBar control value clamping, step increments, and rendering.
 *        進度指示條控制項實作。
 */

#include "ui/controls/ProgressBar.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/theme/Theme.hpp"
#include <algorithm>
#include <utility>

namespace cppui {
namespace controls {

const input::RoutedEvent ProgressBar::ValueChangedEvent(106, "ValueChanged", input::RoutingStrategy::Bubble);

ProgressBar::ProgressBar() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(core::Color(30, 35, 45, 255));
    SetBorderBrush(theme.Colors().controlBorder);
    SetBorderThickness(core::Thickness(1.0f));
    SetCornerRadius(theme.Metrics().cornerRadiusSmall);
    m_progressColor = theme.Colors().accentPrimary;
    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;
}

auto ProgressBar::SetMinimum(const float min) -> void {
    m_minimum = min;
    if (m_maximum < m_minimum) {
        m_maximum = m_minimum;
    }
    SetValue(m_value);
}

auto ProgressBar::SetMaximum(const float max) -> void {
    m_maximum = max;
    if (m_minimum > m_maximum) {
        m_minimum = m_maximum;
    }
    SetValue(m_value);
}

auto ProgressBar::SetValue(const float val) -> void {
    const float clamped = compat::clamp(val, m_minimum, m_maximum);
    if (m_value != clamped) {
        m_value = clamped;
        InvalidateVisual();

        input::RoutedEventArgs args(ValueChangedEvent, this);
        RaiseEvent(args);
    }
}

auto ProgressBar::PerformStep() -> void {
    SetValue(m_value + m_step);
}

auto ProgressBar::Increment(const float val) -> void {
    SetValue(m_value + val);
}

auto ProgressBar::SetOrientation(const layout::Orientation orientation) -> void {
    if (m_orientation != orientation) {
        m_orientation = orientation;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto ProgressBar::SetIndeterminate(const bool indeterminate) -> void {
    if (m_isIndeterminate != indeterminate) {
        m_isIndeterminate = indeterminate;
        InvalidateVisual();
    }
}

auto ProgressBar::OnValueChanged(std::function<void(float)> handler) -> void {
    AddHandler(ValueChangedEvent, [this, handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        handler(m_value);
    });
}

auto ProgressBar::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    if (m_orientation == layout::Orientation::Horizontal) {
        return InflateSize(core::Size(150.0f, 16.0f));
    }
    return InflateSize(core::Size(16.0f, 150.0f));
}

auto ProgressBar::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    // Draw track background / 繪製軌道底色
    if (m_cornerRadius > 0.0f) {
        dc.DrawRoundedRectangle(bounds, m_cornerRadius, m_background);
    } else {
        dc.DrawRectangle(bounds, m_background);
    }

    // Compute progress fill ratio / 計算進度長度比例
    const float range = m_maximum - m_minimum;
    const float fraction = (range > 0.0f) ? compat::clamp((m_value - m_minimum) / range, 0.0f, 1.0f) : 0.0f;

    core::Rect fillRect;
    if (m_isIndeterminate) {
        // Indeterminate marquee mode: render a centered 30% indicator bar
        // 未定跑馬燈狀態：在中間繪製 30% 長度的浮動進度區塊
        if (m_orientation == layout::Orientation::Horizontal) {
            const float barW = bounds.width * 0.3f;
            const float barX = (bounds.width - barW) * 0.5f;
            fillRect = core::Rect(barX, bounds.y, barW, bounds.height);
        } else {
            const float barH = bounds.height * 0.3f;
            const float barY = (bounds.height - barH) * 0.5f;
            fillRect = core::Rect(bounds.x, barY, bounds.width, barH);
        }
    } else {
        if (m_orientation == layout::Orientation::Horizontal) {
            const float fillW = bounds.width * fraction;
            fillRect = core::Rect(bounds.x, bounds.y, fillW, bounds.height);
        } else {
            const float fillH = bounds.height * fraction;
            const float fillY = bounds.Bottom() - fillH;
            fillRect = core::Rect(bounds.x, fillY, bounds.width, fillH);
        }
    }

    if (fillRect.width > 0.0f && fillRect.height > 0.0f) {
        if (m_cornerRadius > 0.0f) {
            dc.DrawRoundedRectangle(fillRect, m_cornerRadius, m_progressColor);
        } else {
            dc.DrawRectangle(fillRect, m_progressColor);
        }
    }

    // Draw outer border / 繪製外框
    if (m_borderBrush.a > 0 && m_borderThickness.top > 0.0f) {
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.Right(), bounds.y), m_borderBrush, m_borderThickness.top);
        dc.DrawLine(core::Point(bounds.x, bounds.Bottom()), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.bottom);
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.x, bounds.Bottom()), m_borderBrush, m_borderThickness.left);
        dc.DrawLine(core::Point(bounds.Right(), bounds.y), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.right);
    }
}

auto ProgressBar::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    if (!m_hasExplicitBackground) {
        m_background = core::Color(30, 35, 45, 255);
    }
    if (!m_hasExplicitBorder) {
        m_borderBrush = theme.Colors().controlBorder;
    }
    m_progressColor = theme.Colors().accentPrimary;
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
