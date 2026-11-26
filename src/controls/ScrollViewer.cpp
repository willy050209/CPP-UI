// filepath: src/controls/ScrollViewer.cpp
/**
 * @file ScrollViewer.cpp
 * @brief Implements ScrollViewer control with viewport scrolling, pointer thumb dragging, wheel scrolling, and theme-adaptive scrollbars.
 *        實作 ScrollViewer 滾動容器控制項，包含視區滾動、滑鼠滾輪、滑塊拖曳互動與主題自適應卷軸繪製。
 */

#include "ui/controls/ScrollViewer.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace cppui {
namespace controls {

ScrollViewer::ScrollViewer() : ContentControl() {
    SetClipToBounds(true);
    InitializeHandlers();
}

ScrollViewer::ScrollViewer(std::shared_ptr<core::UIElement> content)
    : ContentControl(std::move(content)) {
    SetClipToBounds(true);
    InitializeHandlers();
}

auto ScrollViewer::InitializeHandlers() -> void {
    OnPointerWheel([this](input::PointerEventArgs& e) -> void {
        const std::int32_t deltaY = e.GetWheelDeltaY();
        if (deltaY != 0 && m_extentHeight > m_viewportHeight) {
            const float deltaSteps = static_cast<float>(deltaY) / 120.0f;
            SetVerticalOffset(m_verticalOffset - deltaSteps * m_scrollStep);
            e.SetHandled(true);
        }
    });

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled || !e.IsLeftButton()) {
            return;
        }
        if (m_extentHeight <= m_viewportHeight) {
            return;
        }

        const core::Point pos = e.GetPosition(this);
        const core::Rect thumbRect = GetThumbRect();
        const core::Rect trackRect = GetTrackRect();

        if (thumbRect.Contains(pos)) {
            m_isDraggingThumb = true;
            m_dragStartMouseY = pos.y;
            m_dragStartOffset = m_verticalOffset;
            input::InputManager::Get().CapturePointer(this);
            InvalidateVisual();
            e.SetHandled(true);
        } else if (trackRect.Contains(pos)) {
            if (pos.y < thumbRect.y) {
                PageUp();
            } else {
                PageDown();
            }
            e.SetHandled(true);
        }
    });

    OnPointerMoved([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const core::Point pos = e.GetPosition(this);
        if (m_isDraggingThumb) {
            const float deltaY = pos.y - m_dragStartMouseY;
            const float thumbH = GetThumbRect().height;
            const float trackScrollable = m_viewportHeight - thumbH;
            const float maxScroll = m_extentHeight - m_viewportHeight;
            if (trackScrollable > 0.0f && maxScroll > 0.0f) {
                const float offsetDelta = (deltaY / trackScrollable) * maxScroll;
                SetVerticalOffset(m_dragStartOffset + offsetDelta);
            }
            e.SetHandled(true);
        } else {
            const bool wasHovered = m_isThumbHovered;
            m_isThumbHovered = GetThumbRect().Contains(pos);
            if (wasHovered != m_isThumbHovered) {
                InvalidateVisual();
            }
        }
    });

    OnPointerReleased([this](input::PointerEventArgs& e) -> void {
        if (m_isDraggingThumb) {
            m_isDraggingThumb = false;
            input::InputManager::Get().ReleasePointerCapture(this);
            InvalidateVisual();
            e.SetHandled(true);
        }
    });

    OnPointerExited([this](input::PointerEventArgs&) -> void {
        if (m_isThumbHovered && !m_isDraggingThumb) {
            m_isThumbHovered = false;
            InvalidateVisual();
        }
    });
}

auto ScrollViewer::SetVerticalOffset(const float offset) -> void {
    const float maxOffset = (std::max)(0.0f, m_extentHeight - m_viewportHeight);
    const float clamped = compat::clamp(offset, 0.0f, maxOffset);
    if (std::abs(m_verticalOffset - clamped) > 0.001f) {
        m_verticalOffset = clamped;
        InvalidateArrange();
        InvalidateVisual();
    }
}

auto ScrollViewer::SetHorizontalOffset(const float offset) -> void {
    const float maxOffset = (std::max)(0.0f, m_extentWidth - m_viewportWidth);
    const float clamped = compat::clamp(offset, 0.0f, maxOffset);
    if (std::abs(m_horizontalOffset - clamped) > 0.001f) {
        m_horizontalOffset = clamped;
        InvalidateArrange();
        InvalidateVisual();
    }
}

auto ScrollViewer::SetScrollStep(const float step) noexcept -> void {
    m_scrollStep = (std::max)(1.0f, step);
}

auto ScrollViewer::SetScrollBarWidth(const float width) noexcept -> void {
    m_scrollBarWidth = (std::max)(4.0f, width);
    InvalidateArrange();
    InvalidateVisual();
}

auto ScrollViewer::ScrollToHome() -> void {
    SetVerticalOffset(0.0f);
}

auto ScrollViewer::ScrollToEnd() -> void {
    SetVerticalOffset(m_extentHeight);
}

auto ScrollViewer::LineUp() -> void {
    SetVerticalOffset(m_verticalOffset - m_scrollStep);
}

auto ScrollViewer::LineDown() -> void {
    SetVerticalOffset(m_verticalOffset + m_scrollStep);
}

auto ScrollViewer::PageUp() -> void {
    SetVerticalOffset(m_verticalOffset - m_viewportHeight);
}

auto ScrollViewer::PageDown() -> void {
    SetVerticalOffset(m_verticalOffset + m_viewportHeight);
}

auto ScrollViewer::MeasureOverride(const core::Size availableSize) -> core::Size {
    if (m_content) {
        const core::Size unconstrainedSize(availableSize.width, 10000000.0f);
        m_content->Measure(unconstrainedSize);
        const core::Size contentDesired = m_content->GetDesiredSize();
        m_extentWidth = contentDesired.width;
        m_extentHeight = contentDesired.height;
    } else {
        m_extentWidth = 0.0f;
        m_extentHeight = 0.0f;
    }

    const float w = (m_width >= 0.0f) ? m_width : (std::min)(availableSize.width, m_extentWidth);
    const float h = (m_height >= 0.0f) ? m_height : (std::min)(availableSize.height, m_extentHeight);
    return core::Size(w, h);
}

auto ScrollViewer::ArrangeOverride(const core::Size finalSize) -> void {
    m_viewportWidth = finalSize.width;
    m_viewportHeight = finalSize.height;

    const float maxOffsetY = (std::max)(0.0f, m_extentHeight - m_viewportHeight);
    m_verticalOffset = compat::clamp(m_verticalOffset, 0.0f, maxOffsetY);

    const float maxOffsetX = (std::max)(0.0f, m_extentWidth - m_viewportWidth);
    m_horizontalOffset = compat::clamp(m_horizontalOffset, 0.0f, maxOffsetX);

    if (m_content) {
        const bool needsScrollbar = (m_extentHeight > m_viewportHeight);
        const float baseW = needsScrollbar
            ? (std::max)(0.0f, finalSize.width - m_scrollBarWidth)
            : finalSize.width;
        const float contentW = (std::max)(m_extentWidth, baseW);
        const float contentH = (std::max)(m_extentHeight, finalSize.height);

        m_content->Arrange(core::Rect(-m_horizontalOffset, -m_verticalOffset, contentW, contentH));
    }
}

auto ScrollViewer::GetTrackRect() const noexcept -> core::Rect {
    return core::Rect(m_viewportWidth - m_scrollBarWidth, 0.0f, m_scrollBarWidth, m_viewportHeight);
}

auto ScrollViewer::GetThumbRect() const noexcept -> core::Rect {
    const float maxOffset = (std::max)(0.0f, m_extentHeight - m_viewportHeight);
    if (maxOffset <= 0.0f || m_viewportHeight <= 0.0f) {
        return core::Rect(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const float thumbH = (std::max)(24.0f, m_viewportHeight * (m_viewportHeight / m_extentHeight));
    const float trackScrollable = m_viewportHeight - thumbH;
    const float thumbY = (trackScrollable > 0.0f && maxOffset > 0.0f)
        ? (m_verticalOffset / maxOffset) * trackScrollable
        : 0.0f;

    return core::Rect(
        m_viewportWidth - m_scrollBarWidth + 1.0f,
        thumbY + 1.0f,
        (std::max)(2.0f, m_scrollBarWidth - 2.0f),
        (std::max)(4.0f, thumbH - 2.0f)
    );
}

auto ScrollViewer::OnRender(rendering::DrawingContext& dc) -> void {
    ContentControl::OnRender(dc);
}

auto ScrollViewer::OnPostRender(rendering::DrawingContext& dc) -> void {
    const bool showV = (m_verticalScrollBarVisibility == ScrollBarVisibility::Visible)
        || (m_verticalScrollBarVisibility == ScrollBarVisibility::Auto
            && m_extentHeight > m_viewportHeight && m_viewportHeight > 0.0f);

    if (showV && m_viewportHeight > 0.0f) {
        // Draw vertical scrollbar track
        // 繪製卷軸軌道
        dc.DrawRectangle(GetTrackRect(), m_trackColor);

        // Draw vertical scrollbar thumb
        // 繪製卷軸滑塊
        const core::Color thumbClr = m_isDraggingThumb
            ? m_thumbPressedColor
            : (m_isThumbHovered ? m_thumbHoverColor : m_thumbColor);

        const core::Rect thumbRect = GetThumbRect();
        const float radius = (std::min)(thumbRect.width, thumbRect.height) * 0.5f;
        dc.DrawRoundedRectangle(thumbRect, radius, thumbClr);
    }
}

auto ScrollViewer::ApplyTheme(const theme::Theme& theme) -> void {
    ContentControl::ApplyTheme(theme);
    const auto& colors = theme.Colors();

    // Adapt scrollbar colors according to light/dark theme mode
    // 依據主題明暗模式微調卷軸色彩
    if (theme.GetMode() == theme::ThemeMode::Dark) {
        m_trackColor        = core::Color(25, 28, 38, 140);
        m_thumbColor        = core::Color(90, 105, 130, 180);
        m_thumbHoverColor   = core::Color(120, 140, 170, 220);
        m_thumbPressedColor = colors.accentPrimary;
    } else {
        m_trackColor        = core::Color(225, 230, 238, 160);
        m_thumbColor        = core::Color(160, 170, 185, 200);
        m_thumbHoverColor   = core::Color(130, 140, 160, 240);
        m_thumbPressedColor = colors.accentPrimary;
    }
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
