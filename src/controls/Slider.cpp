// filepath: src/controls/Slider.cpp
/**
 * @file Slider.cpp
 * @brief Implementation of the Slider control pointer dragging, keyboard stepping, and rendering.
 *        數值滑桿控制項實作，支援指標拖曳、鍵盤步進與軌道旋鈕繪製。
 */

#include "ui/controls/Slider.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/theme/Theme.hpp"
#include <algorithm>
#include <utility>

namespace cppui {
namespace controls {

const input::RoutedEvent Slider::ValueChangedEvent(107, "ValueChanged", input::RoutingStrategy::Bubble);

Slider::Slider() {
    InitializeHandlers();
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    m_activeTrackColor = theme.Colors().accentPrimary;
    m_trackColor = theme.Colors().controlBorder;
    m_thumbColor = core::Color(240, 245, 255, 255);
}

Slider::Slider(const float min, const float max, const float value) : Slider() {
    m_minimum = min;
    m_maximum = (max >= min) ? max : min;
    m_value = compat::clamp(value, m_minimum, m_maximum);
}

auto Slider::InitializeHandlers() -> void {
    SetFocusable(true);
    SetTabStop(true);

    OnPointerEntered([this](input::PointerEventArgs&) -> void {
        if (!m_enabled) {
            return;
        }
        m_isHovered = true;
        InvalidateVisual();
    });

    OnPointerExited([this](input::PointerEventArgs&) -> void {
        if (!m_enabled) {
            return;
        }
        m_isHovered = false;
        InvalidateVisual();
    });

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled || !e.IsLeftButton()) {
            return;
        }
        input::FocusManager::Get().SetFocus(this);
        input::InputManager::Get().CapturePointer(this);
        m_isDragging = true;
        UpdateValueFromPosition(e.GetPosition(this));
        InvalidateVisual();
        e.SetHandled(true);
    });

    OnPointerMoved([this](input::PointerEventArgs& e) -> void {
        if (m_isDragging) {
            UpdateValueFromPosition(e.GetPosition(this));
            e.SetHandled(true);
        }
    });

    OnPointerReleased([this](input::PointerEventArgs& e) -> void {
        if (m_isDragging && e.IsLeftButton()) {
            input::InputManager::Get().ReleasePointerCapture(this);
            m_isDragging = false;
            InvalidateVisual();
            e.SetHandled(true);
        }
    });

    OnKeyDown([this](input::KeyEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const input::Key key = e.GetKey();
        if (key == input::Key::Left || key == input::Key::Down) {
            SetValue(m_value - m_smallChange);
            e.SetHandled(true);
        } else if (key == input::Key::Right || key == input::Key::Up) {
            SetValue(m_value + m_smallChange);
            e.SetHandled(true);
        } else if (key == input::Key::PageUp) {
            SetValue(m_value + m_largeChange);
            e.SetHandled(true);
        } else if (key == input::Key::PageDown) {
            SetValue(m_value - m_largeChange);
            e.SetHandled(true);
        } else if (key == input::Key::Home) {
            SetValue(m_minimum);
            e.SetHandled(true);
        } else if (key == input::Key::End) {
            SetValue(m_maximum);
            e.SetHandled(true);
        }
    });
}

auto Slider::SetMinimum(const float min) -> void {
    m_minimum = min;
    if (m_maximum < m_minimum) {
        m_maximum = m_minimum;
    }
    SetValue(m_value);
}

auto Slider::SetMaximum(const float max) -> void {
    m_maximum = max;
    if (m_minimum > m_maximum) {
        m_minimum = m_maximum;
    }
    SetValue(m_value);
}

auto Slider::SetValue(const float val) -> void {
    const float clamped = compat::clamp(val, m_minimum, m_maximum);
    if (m_value != clamped) {
        m_value = clamped;
        InvalidateVisual();

        input::RoutedEventArgs args(ValueChangedEvent, this);
        RaiseEvent(args);
    }
}

auto Slider::SetOrientation(const layout::Orientation orientation) -> void {
    if (m_orientation != orientation) {
        m_orientation = orientation;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto Slider::OnValueChanged(std::function<void(float)> handler) -> void {
    AddHandler(ValueChangedEvent, [this, handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        handler(m_value);
    });
}

auto Slider::UpdateValueFromPosition(const core::Point pos) -> void {
    const core::Size sz = GetRenderBounds().GetSize();
    if (sz.width <= 0.0f || sz.height <= 0.0f) {
        return;
    }

    const float range = m_maximum - m_minimum;
    if (range <= 0.0f) {
        return;
    }

    if (m_orientation == layout::Orientation::Horizontal) {
        const float usableW = (std::max)(1.0f, sz.width - m_thumbRadius * 2.0f);
        const float relX = compat::clamp(pos.x - m_thumbRadius, 0.0f, usableW);
        const float frac = relX / usableW;
        SetValue(m_minimum + frac * range);
    } else {
        const float usableH = (std::max)(1.0f, sz.height - m_thumbRadius * 2.0f);
        const float relY = compat::clamp(pos.y - m_thumbRadius, 0.0f, usableH);
        const float frac = 1.0f - (relY / usableH);
        SetValue(m_minimum + frac * range);
    }
}

auto Slider::GetThumbRect() const noexcept -> core::Rect {
    const core::Size sz = GetRenderBounds().GetSize();
    const float diameter = m_thumbRadius * 2.0f;
    const float range = m_maximum - m_minimum;
    const float frac = (range > 0.0f) ? compat::clamp((m_value - m_minimum) / range, 0.0f, 1.0f) : 0.0f;

    if (m_orientation == layout::Orientation::Horizontal) {
        const float usableW = (std::max)(0.0f, sz.width - diameter);
        const float x = usableW * frac;
        const float y = (sz.height - diameter) * 0.5f;
        return core::Rect(x, y, diameter, diameter);
    }
    const float usableH = (std::max)(0.0f, sz.height - diameter);
    const float x = (sz.width - diameter) * 0.5f;
    const float y = usableH * (1.0f - frac);
    return core::Rect(x, y, diameter, diameter);
}

auto Slider::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    if (m_orientation == layout::Orientation::Horizontal) {
        return InflateSize(core::Size(150.0f, 24.0f));
    }
    return InflateSize(core::Size(24.0f, 150.0f));
}

auto Slider::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    const float trackThickness = 4.0f;
    const core::Rect thumb = GetThumbRect();

    // Draw slider track / 繪製軌道槽
    if (m_orientation == layout::Orientation::Horizontal) {
        const float trackY = (bounds.height - trackThickness) * 0.5f;
        const float trackX = m_thumbRadius;
        const float trackW = (std::max)(0.0f, bounds.width - m_thumbRadius * 2.0f);

        const core::Rect trackRect(trackX, trackY, trackW, trackThickness);
        dc.DrawRoundedRectangle(trackRect, trackThickness * 0.5f, m_trackColor);

        // Active highlighted track / 作用中亮色軌道
        const float thumbCenterX = thumb.x + thumb.width * 0.5f;
        const float activeW = (std::max)(0.0f, thumbCenterX - trackX);
        if (activeW > 0.0f) {
            const core::Rect activeRect(trackX, trackY, activeW, trackThickness);
            dc.DrawRoundedRectangle(activeRect, trackThickness * 0.5f, m_activeTrackColor);
        }
    } else {
        const float trackX = (bounds.width - trackThickness) * 0.5f;
        const float trackY = m_thumbRadius;
        const float trackH = (std::max)(0.0f, bounds.height - m_thumbRadius * 2.0f);

        const core::Rect trackRect(trackX, trackY, trackThickness, trackH);
        dc.DrawRoundedRectangle(trackRect, trackThickness * 0.5f, m_trackColor);

        // Active highlighted track (bottom-to-top) / 作用中亮色軌道 (從下至上)
        const float thumbCenterY = thumb.y + thumb.height * 0.5f;
        const float activeH = (std::max)(0.0f, (trackY + trackH) - thumbCenterY);
        if (activeH > 0.0f) {
            const core::Rect activeRect(trackX, thumbCenterY, trackThickness, activeH);
            dc.DrawRoundedRectangle(activeRect, trackThickness * 0.5f, m_activeTrackColor);
        }
    }

    // Draw draggable Thumb / 繪製旋鈕 (Thumb)
    const core::Color thumbFill = m_thumbColor;
    const core::Color thumbBorder = m_isDragging
        ? m_activeTrackColor
        : (m_isHovered ? core::Color(255, 255, 255, 255) : m_activeTrackColor);

    dc.FillEllipse(thumb, thumbFill);
    dc.DrawEllipse(thumb, thumbBorder, 2.0f);

    if (IsFocused()) {
        const core::Rect ring(thumb.x - 2.5f, thumb.y - 2.5f, thumb.width + 5.0f, thumb.height + 5.0f);
        dc.DrawEllipse(ring, m_activeTrackColor, 1.5f);
    }
}

auto Slider::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    m_activeTrackColor = theme.Colors().accentPrimary;
    m_trackColor = theme.Colors().controlBorder;
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
