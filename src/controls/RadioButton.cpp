// filepath: src/controls/RadioButton.cpp
/**
 * @file RadioButton.cpp
 * @brief Implementation of the RadioButton control supporting mutual-exclusion groups and vector rendering.
 *        單選按鈕控制項實作，支援群組互斥選取與向量繪製。
 */

#include "ui/controls/RadioButton.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/Theme.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>

namespace cppui {
namespace controls {

const input::RoutedEvent RadioButton::CheckedEvent(104, "Checked", input::RoutingStrategy::Bubble);
const input::RoutedEvent RadioButton::UncheckedEvent(105, "Unchecked", input::RoutingStrategy::Bubble);

namespace {

// Recursively collects all RadioButton descendants under a visual root
// 遞迴收集指定視覺根節點底下的所有 RadioButton 元件
auto CollectRadioButtons(core::Visual* const root, std::vector<RadioButton*>& outList) -> void {
    if (root == nullptr) {
        return;
    }
    if (auto* const rb = dynamic_cast<RadioButton*>(root)) {
        outList.push_back(rb);
    }
    const std::size_t count = root->GetVisualChildrenCount();
    for (const auto i : compat::views::iota(std::size_t{0}, count)) {
        CollectRadioButtons(root->GetVisualChild(i), outList);
    }
}

} // namespace

RadioButton::RadioButton() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetPadding(core::Thickness(4.0f, 4.0f, 4.0f, 4.0f));
    SetBorderThickness(core::Thickness(0.0f));
    SetBackground(core::Color(0, 0, 0, 0));
    m_checkColor = theme.Colors().accentPrimary;

    OnClick([this]() -> void {
        if (!m_isChecked) {
            SetChecked(true);
        }
    });
}

RadioButton::RadioButton(compat::string_view label) : RadioButton() {
    SetContent(label);
}

auto RadioButton::SetChecked(const bool checked) -> void {
    if (m_isChecked != checked) {
        m_isChecked = checked;
        InvalidateVisual();

        if (m_isChecked) {
            ClearOtherRadioButtonsInGroup();
            input::RoutedEventArgs args(CheckedEvent, this);
            RaiseEvent(args);
        } else {
            input::RoutedEventArgs args(UncheckedEvent, this);
            RaiseEvent(args);
        }
    }
}

auto RadioButton::SetGroupName(compat::string_view name) -> void {
    m_groupName = std::string(name.data(), name.size());
}

auto RadioButton::ClearOtherRadioButtonsInGroup() -> void {
    core::Visual* scope = nullptr;
    if (!m_groupName.empty()) {
        core::Visual* cur = this;
        while (cur->GetVisualParent() != nullptr) {
            cur = cur->GetVisualParent();
        }
        scope = cur;
    } else {
        scope = GetVisualParent();
    }

    if (scope == nullptr) {
        return;
    }

    auto list = std::vector<RadioButton*>{};
    CollectRadioButtons(scope, list);

    // Uncheck other RadioButtons sharing the same group scope
    // 取消選取同群組範圍內的其他 RadioButton
    auto isOtherCheckedInGroup = [this](const RadioButton* const rb) noexcept -> bool {
        if (rb == this || !rb->IsChecked()) {
            return false;
        }
        return m_groupName.empty() ? rb->GetGroupName().empty() : (rb->GetGroupName() == m_groupName);
    };

    for (auto* const rb : list | compat::views::filter(isOtherCheckedInGroup)) {
        rb->SetChecked(false);
    }
}

auto RadioButton::OnCheckedChanged(std::function<void(bool)> handler) -> void {
    AddHandler(CheckedEvent, [handler](input::RoutedEventArgs&) -> void {
        handler(true);
    });
    AddHandler(UncheckedEvent, [handler = std::move(handler)](input::RoutedEventArgs&) -> void {
        handler(false);
    });
}

auto RadioButton::MeasureOverride(const core::Size availableSize) -> core::Size {
    const core::Size deflated = DeflateSize(availableSize);
    const float circleDiameter = m_circleRadius * 2.0f;
    float totalWidth = circleDiameter;

    core::Size contentDesired(0.0f, 0.0f);
    if (m_content) {
        const float availW = (std::max)(0.0f, deflated.width - (circleDiameter + m_boxSpacing));
        m_content->Measure(core::Size(availW, deflated.height));
        contentDesired = m_content->GetDesiredSize();
        totalWidth += m_boxSpacing + contentDesired.width;
    }

    const float totalHeight = (std::max)(circleDiameter, contentDesired.height);
    return InflateSize(core::Size(totalWidth, totalHeight));
}

auto RadioButton::ArrangeOverride(const core::Size finalSize) -> void {
    if (!m_content) {
        return;
    }

    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float circleDiameter = m_circleRadius * 2.0f;
    const float contentX = left + circleDiameter + m_boxSpacing;
    const float contentW = (std::max)(0.0f, finalSize.width - (m_padding.Horizontal() + m_borderThickness.Horizontal() + circleDiameter + m_boxSpacing));
    const float contentH = (std::max)(0.0f, finalSize.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    const float contentY = top + (contentH - m_content->GetDesiredSize().height) * 0.5f;
    m_content->Arrange(core::Rect(contentX, contentY, contentW, m_content->GetDesiredSize().height));
}

auto RadioButton::OnRender(rendering::DrawingContext& dc) -> void {
    const float left = m_padding.left + m_borderThickness.left;
    const float top = m_padding.top + m_borderThickness.top;
    const float h = GetRenderBounds().height - (m_padding.Vertical() + m_borderThickness.Vertical());
    const float circleDiameter = m_circleRadius * 2.0f;
    const float circleY = top + (h - circleDiameter) * 0.5f;

    const core::Rect circleRect(left, circleY, circleDiameter, circleDiameter);

    if (m_isChecked) {
        // Selected state: dark fill, accentPrimary border, and centered solid dot
        // 選取態：外圈填深色，邊框使用 accentPrimary，中心實心圓
        dc.FillEllipse(circleRect, core::Color(25, 30, 42, 255));
        dc.DrawEllipse(circleRect, m_checkColor, 1.5f);

        const float dotRadius = m_circleRadius * 0.5f;
        const core::Rect dotRect(left + m_circleRadius - dotRadius, circleY + m_circleRadius - dotRadius, dotRadius * 2.0f, dotRadius * 2.0f);
        dc.FillEllipse(dotRect, m_checkColor);
    } else {
        // Unselected state / 未選取態
        const core::Color bg = m_isHovered ? core::Color(45, 52, 65, 255) : core::Color(30, 35, 45, 255);
        dc.FillEllipse(circleRect, bg);
        dc.DrawEllipse(circleRect, m_normalBorder, 1.5f);
    }

    if (IsFocused()) {
        const core::Rect ring(circleRect.x - 2.0f, circleRect.y - 2.0f, circleRect.width + 4.0f, circleRect.height + 4.0f);
        dc.DrawEllipse(ring, m_focusBorder, 1.5f);
    }
}

auto RadioButton::ApplyTheme(const theme::Theme& theme) -> void {
    Button::ApplyTheme(theme);
    m_checkColor = theme.Colors().accentPrimary;
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
