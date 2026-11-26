// filepath: src/controls/CheckBox.cpp
/**
 * @file CheckBox.cpp
 * @brief Implementation of the CheckBox control state machine, layout, and vector rendering.
 *        實作 CheckBox 核取方塊控制項之狀態切換、排版與向量繪製。
 */

#include "ui/controls/CheckBox.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "ui/theme/Theme.hpp"
#include <algorithm>
#include <utility>

namespace cppui {
namespace controls {

const input::RoutedEvent CheckBox::CheckedEvent(101, "Checked", input::RoutingStrategy::Bubble);
const input::RoutedEvent CheckBox::UncheckedEvent(102, "Unchecked", input::RoutingStrategy::Bubble);
const input::RoutedEvent CheckBox::IndeterminateEvent(103, "Indeterminate", input::RoutingStrategy::Bubble);

CheckBox::CheckBox() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetPadding(core::Thickness(4.0f, 4.0f, 4.0f, 4.0f));
    SetBorderThickness(core::Thickness(0.0f));
    SetBackground(core::Color(0, 0, 0, 0));
    SetCornerRadius(theme.Metrics().cornerRadiusSmall);
    m_checkColor = theme.Colors().accentPrimary;

    // Toggle check state on click / 點擊時切換打勾狀態
    OnClick([this]() -> void {
        Toggle();
    });
}

CheckBox::CheckBox(compat::string_view label) : CheckBox() {
    SetContent(label);
}

auto CheckBox::SetChecked(const bool checked) -> void {
    SetCheckState(checked ? CheckState::Checked : CheckState::Unchecked);
}

auto CheckBox::SetCheckState(const CheckState state) -> void {
    if (m_checkState != state) {
        m_checkState = state;
        InvalidateVisual();

        if (m_checkState == CheckState::Checked) {
            input::RoutedEventArgs args(CheckedEvent, this);
            RaiseEvent(args);
        } else if (m_checkState == CheckState::Unchecked) {
            input::RoutedEventArgs args(UncheckedEvent, this);
            RaiseEvent(args);
        } else {
            input::RoutedEventArgs args(IndeterminateEvent, this);
            RaiseEvent(args);
        }
    }
}

auto CheckBox::Toggle() -> void {
    if (m_isThreeState) {
        if (m_checkState == CheckState::Unchecked) {
            SetCheckState(CheckState::Checked);
        } else if (m_checkState == CheckState::Checked) {
            SetCheckState(CheckState::Indeterminate);
        } else {
            SetCheckState(CheckState::Unchecked);
        }
    } else {
        SetCheckState(m_checkState == CheckState::Checked ? CheckState::Unchecked : CheckState::Checked);
    }
}

auto CheckBox::OnCheckedChanged(std::function<void(bool)> handler) -> void {
    AddHandler(CheckedEvent, [handler](input::RoutedEventArgs&) -> void {
        handler(true);
    });
    AddHandler(UncheckedEvent, [handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        handler(false);
    });
}

auto CheckBox::OnIndeterminate(std::function<void()> handler) -> void {
    AddHandler(IndeterminateEvent, [handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        handler();
    });
}

auto CheckBox::MeasureOverride(const core::Size availableSize) -> core::Size {
    const core::Size deflated = DeflateSize(availableSize);
    float boxTotalWidth = m_boxSize;

    core::Size contentDesired(0.0f, 0.0f);
    if (m_content) {
        const float availW = (std::max)(0.0f, deflated.width - (m_boxSize + m_boxSpacing));
        m_content->Measure(core::Size(availW, deflated.height));
        contentDesired = m_content->GetDesiredSize();
        boxTotalWidth += m_boxSpacing + contentDesired.width;
    }

    const float totalHeight = (std::max)(m_boxSize, contentDesired.height);
    return InflateSize(core::Size(boxTotalWidth, totalHeight));
}

auto CheckBox::ArrangeOverride(const core::Size finalSize) -> void {
    if (!m_content) {
        return;
    }

    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float contentX = left + m_boxSize + m_boxSpacing;
    const float contentW = (std::max)(0.0f, finalSize.width - (m_padding.Horizontal() + m_borderThickness.Horizontal() + m_boxSize + m_boxSpacing));
    const float contentH = (std::max)(0.0f, finalSize.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    // Vertically center the label content / 垂直置中配置標籤
    const float contentY = top + (contentH - m_content->GetDesiredSize().height) * 0.5f;
    m_content->Arrange(core::Rect(contentX, contentY, contentW, m_content->GetDesiredSize().height));
}

auto CheckBox::OnRender(rendering::DrawingContext& dc) -> void {
    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float h = GetRenderBounds().height - (m_padding.Vertical() + m_borderThickness.Vertical());
    const float boxY = top + (h - m_boxSize) * 0.5f;

    const core::Rect boxRect(left, boxY, m_boxSize, m_boxSize);

    // Draw check box indicator / 繪製方框
    if (m_checkState == CheckState::Checked) {
        // Checked state: accent fill + white vector check mark
        // 勾選態：藍色填色 + 白色向量勾號
        dc.DrawRoundedRectangle(boxRect, m_cornerRadius, m_checkColor);
        dc.DrawLine(core::Point(left + 4.0f, boxY + 9.5f), core::Point(left + 7.5f, boxY + 13.5f), core::Color(255, 255, 255, 255), 2.0f);
        dc.DrawLine(core::Point(left + 7.5f, boxY + 13.5f), core::Point(left + 14.0f, boxY + 5.0f), core::Color(255, 255, 255, 255), 2.0f);
    } else if (m_checkState == CheckState::Indeterminate) {
        // Indeterminate state: accent fill + centered white solid square
        // 未定態：藍色填色 + 中央白色實心小正方形
        dc.DrawRoundedRectangle(boxRect, m_cornerRadius, m_checkColor);
        const core::Rect dotRect(left + 4.5f, boxY + 4.5f, m_boxSize - 9.0f, m_boxSize - 9.0f);
        dc.DrawRectangle(dotRect, core::Color(255, 255, 255, 255));
    } else {
        // Unchecked state: dark fill + border outline
        // 未勾選態：深色底 + 灰色框
        const core::Color bg = m_isHovered ? core::Color(45, 52, 65, 255) : core::Color(30, 35, 45, 255);
        dc.DrawRoundedRectangle(boxRect, m_cornerRadius, bg);
        dc.DrawLine(core::Point(boxRect.x, boxRect.y), core::Point(boxRect.Right(), boxRect.y), m_normalBorder, 1.5f);
        dc.DrawLine(core::Point(boxRect.x, boxRect.Bottom()), core::Point(boxRect.Right(), boxRect.Bottom()), m_normalBorder, 1.5f);
        dc.DrawLine(core::Point(boxRect.x, boxRect.y), core::Point(boxRect.x, boxRect.Bottom()), m_normalBorder, 1.5f);
        dc.DrawLine(core::Point(boxRect.Right(), boxRect.y), core::Point(boxRect.Right(), boxRect.Bottom()), m_normalBorder, 1.5f);
    }

    // Focus ring glow / 獲焦外框光暈
    if (IsFocused()) {
        const core::Rect ring(boxRect.x - 2.0f, boxRect.y - 2.0f, boxRect.width + 4.0f, boxRect.height + 4.0f);
        dc.DrawRoundedRectangle(ring, m_cornerRadius + 2.0f, m_focusBorder);
    }
}

auto CheckBox::ApplyTheme(const theme::Theme& theme) -> void {
    Button::ApplyTheme(theme);
    m_checkColor = theme.Colors().accentPrimary;
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
