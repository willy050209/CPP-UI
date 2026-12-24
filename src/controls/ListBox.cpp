// filepath: src/controls/ListBox.cpp
/**
 * @file ListBox.cpp
 * @brief Implements ListBox item management, virtualized rendering, pointer selection, and keyboard navigation.
 *        實作 ListBox 清單方塊控制項之項目管理、虛擬化切片繪製、滑鼠選取與鍵盤導航。
 */

#include "ui/controls/ListBox.hpp"
#include "compat/Compat.hpp"
#include "ui/input/FocusManager.hpp"
#include "compat/Compat.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "compat/Compat.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/Theme.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

const input::RoutedEvent ListBox::SelectedIndexChangedEvent(108, "SelectedIndexChanged", input::RoutingStrategy::Bubble);

ListBox::ListBox() {
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(theme.Colors().surfaceBackground);
    SetBorderBrush(theme.Colors().controlBorder);
    SetBorderThickness(core::Thickness(1.0f));
    SetPadding(core::Thickness(2.0f, 2.0f, 2.0f, 2.0f));
    SetCornerRadius(theme.Metrics().cornerRadiusSmall);
    SetForeground(theme.Colors().textPrimary);

    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;
    m_hasExplicitBackground = false;
    m_hasExplicitBorder = false;
    m_hasExplicitForeground = false;

    InitializeHandlers();
}

auto ListBox::InitializeHandlers() -> void {
    SetFocusable(true);
    SetTabStop(true);

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled || !e.IsLeftButton()) {
            return;
        }
        input::FocusManager::Get().SetFocus(this);

        const core::Point pt = e.GetPosition(this);
        const float topOffset = m_padding.top + m_borderThickness.top;
        const float relY = pt.y - topOffset + m_scrollOffset;

        if (relY >= 0.0f) {
            const std::int32_t idx = static_cast<std::int32_t>(relY / m_itemHeight);
            if (idx >= 0 && idx < static_cast<std::int32_t>(m_items.size())) {
                SetSelectedIndex(idx);
            }
        }
        e.SetHandled(true);
    });

    OnPointerWheel([this](input::PointerEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const float delta = static_cast<float>(e.GetWheelDeltaY());
        if (delta != 0.0f) {
            SetScrollOffset(m_scrollOffset - delta * 0.5f);
            e.SetHandled(true);
        }
    });

    OnKeyDown([this](input::KeyEventArgs& e) -> void {
        if (!m_enabled) {
            return;
        }
        const input::Key key = e.GetKey();

        if (key == input::Key::Up) {
            if (m_selectedIndex > 0) {
                SetSelectedIndex(m_selectedIndex - 1);
                ScrollIntoView(m_selectedIndex);
                e.SetHandled(true);
            } else if (m_selectedIndex == -1 && !m_items.empty()) {
                SetSelectedIndex(0);
                ScrollIntoView(0);
                e.SetHandled(true);
            }
        } else if (key == input::Key::Down) {
            if (m_selectedIndex + 1 < static_cast<std::int32_t>(m_items.size())) {
                SetSelectedIndex(m_selectedIndex + 1);
                ScrollIntoView(m_selectedIndex);
                e.SetHandled(true);
            } else if (m_selectedIndex == -1 && !m_items.empty()) {
                SetSelectedIndex(0);
                ScrollIntoView(0);
                e.SetHandled(true);
            }
        } else if (key == input::Key::Home) {
            if (!m_items.empty()) {
                SetSelectedIndex(0);
                ScrollIntoView(0);
                e.SetHandled(true);
            }
        } else if (key == input::Key::End) {
            if (!m_items.empty()) {
                SetSelectedIndex(static_cast<std::int32_t>(m_items.size() - 1));
                ScrollIntoView(m_selectedIndex);
                e.SetHandled(true);
            }
        }
    });
}

auto ListBox::AddItem(const compat::string_view item) -> void {
    m_items.emplace_back(item.data(), item.size());
    InvalidateMeasure();
    InvalidateVisual();
}

auto ListBox::InsertItem(const std::size_t index, const compat::string_view item) -> void {
    if (index > m_items.size()) {
        throw std::out_of_range("ListBox::InsertItem: index out of range");
    }
    m_items.insert(m_items.begin() + static_cast<std::ptrdiff_t>(index), std::string(item.data(), item.size()));
    if (m_selectedIndex >= static_cast<std::int32_t>(index)) {
        m_selectedIndex++;
    }
    InvalidateMeasure();
    InvalidateVisual();
}

auto ListBox::RemoveItem(const std::size_t index) -> void {
    if (index >= m_items.size()) {
        throw std::out_of_range("ListBox::RemoveItem: index out of range");
    }
    m_items.erase(m_items.begin() + static_cast<std::ptrdiff_t>(index));

    if (m_selectedIndex == static_cast<std::int32_t>(index)) {
        if (m_items.empty()) {
            m_selectedIndex = -1;
            RaiseSelectedIndexChanged();
        } else if (m_selectedIndex >= static_cast<std::int32_t>(m_items.size())) {
            m_selectedIndex = static_cast<std::int32_t>(m_items.size()) - 1;
            RaiseSelectedIndexChanged();
        } else {
            RaiseSelectedIndexChanged();
        }
    } else if (m_selectedIndex > static_cast<std::int32_t>(index)) {
        m_selectedIndex--;
    }

    InvalidateMeasure();
    InvalidateVisual();
}

auto ListBox::ClearItems() -> void {
    m_items.clear();
    if (m_selectedIndex != -1) {
        m_selectedIndex = -1;
        RaiseSelectedIndexChanged();
    }
    InvalidateMeasure();
    InvalidateVisual();
}

auto ListBox::GetItem(const std::size_t index) const -> compat::string_view {
    if (index >= m_items.size()) {
        throw std::out_of_range("ListBox::GetItem: index out of range");
    }
    return m_items[index];
}

auto ListBox::SetSelectedIndex(const std::int32_t index) -> void {
    if (index < -1 || index >= static_cast<std::int32_t>(m_items.size())) {
        throw std::out_of_range("ListBox::SetSelectedIndex: index out of range");
    }
    if (m_selectedIndex != index) {
        m_selectedIndex = index;
        InvalidateVisual();
        RaiseSelectedIndexChanged();
    }
}

auto ListBox::GetSelectedItem() const noexcept -> compat::string_view {
    if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<std::int32_t>(m_items.size())) {
        return m_items[static_cast<std::size_t>(m_selectedIndex)];
    }
    return compat::string_view{};
}

auto ListBox::SetSelectedItem(const compat::string_view item) -> void {
    const auto it = compat::ranges::find(m_items, item);
    if (it != m_items.end()) {
        SetSelectedIndex(static_cast<std::int32_t>(std::distance(m_items.begin(), it)));
        return;
    }
    SetSelectedIndex(-1);
}

auto ListBox::SetItemHeight(const float height) -> void {
    if (height <= 0.0f) {
        throw std::invalid_argument("ListBox::SetItemHeight: height must be positive");
    }
    if (m_itemHeight != height) {
        m_itemHeight = height;
        InvalidateMeasure();
        InvalidateVisual();
    }
}

auto ListBox::SetVirtualizationEnabled(const bool enable) -> void {
    if (m_virtualizationEnabled != enable) {
        m_virtualizationEnabled = enable;
        InvalidateVisual();
    }
}

auto ListBox::SetScrollOffset(const float offset) -> void {
    const float contentH = (std::max)(0.0f, GetRenderBounds().height - (m_padding.Vertical() + m_borderThickness.Vertical()));
    const float maxScroll = (std::max)(0.0f, static_cast<float>(m_items.size()) * m_itemHeight - contentH);
    const float clamped = compat::clamp(offset, 0.0f, maxScroll);
    if (m_scrollOffset != clamped) {
        m_scrollOffset = clamped;
        InvalidateVisual();
    }
}

auto ListBox::ScrollIntoView(const std::int32_t index) -> void {
    if (index < 0 || index >= static_cast<std::int32_t>(m_items.size())) {
        return;
    }
    const float itemTop = static_cast<float>(index) * m_itemHeight;
    const float itemBottom = itemTop + m_itemHeight;
    float viewH = GetRenderBounds().height - (m_padding.Vertical() + m_borderThickness.Vertical());
    if (viewH <= 0.0f) {
        viewH = 200.0f;
    }

    if (itemTop < m_scrollOffset) {
        SetScrollOffset(itemTop);
    } else if (itemBottom > m_scrollOffset + viewH) {
        SetScrollOffset(itemBottom - viewH);
    }
}

auto ListBox::OnSelectedIndexChanged(std::function<void(std::int32_t)> handler) -> void {
    AddHandler(SelectedIndexChangedEvent, [handler = std::move(handler), this](input::RoutedEventArgs&) -> void {
        if (handler) {
            handler(m_selectedIndex);
        }
    });
}

auto ListBox::RaiseSelectedIndexChanged() -> void {
    input::RoutedEventArgs args(SelectedIndexChangedEvent, this);
    RaiseEvent(args);
}

auto ListBox::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    constexpr float width = 120.0f;
    const float height = m_padding.Vertical() + m_borderThickness.Vertical() + m_itemHeight * static_cast<float>(m_items.size());
    return core::Size(width, (std::max)(24.0f, height));
}

auto ListBox::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect bounds(core::Point(0.0f, 0.0f), GetRenderBounds().GetSize());
    if (bounds.width <= 0.0f || bounds.height <= 0.0f) {
        return;
    }

    if (m_cornerRadius > 0.0f) {
        dc.DrawRoundedRectangle(bounds, m_cornerRadius, m_background);
    } else {
        dc.DrawRectangle(bounds, m_background);
    }

    if (m_borderBrush.a > 0 && m_borderThickness.top > 0.0f) {
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.Right(), bounds.y), m_borderBrush, m_borderThickness.top);
        dc.DrawLine(core::Point(bounds.x, bounds.Bottom()), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.bottom);
        dc.DrawLine(core::Point(bounds.x, bounds.y), core::Point(bounds.x, bounds.Bottom()), m_borderBrush, m_borderThickness.left);
        dc.DrawLine(core::Point(bounds.Right(), bounds.y), core::Point(bounds.Right(), bounds.Bottom()), m_borderBrush, m_borderThickness.right);
    }

    const float contentX = bounds.x + m_padding.left + m_borderThickness.left;
    const float contentY = bounds.y + m_padding.top + m_borderThickness.top;
    const float contentW = (std::max)(0.0f, bounds.width - (m_padding.Horizontal() + m_borderThickness.Horizontal()));
    const float contentH = (std::max)(0.0f, bounds.height - (m_padding.Vertical() + m_borderThickness.Vertical()));

    if (contentW <= 0.0f || contentH <= 0.0f) {
        return;
    }

    dc.PushClip(core::Rect(contentX, contentY, contentW, contentH));

    const float maxScroll = (std::max)(0.0f, static_cast<float>(m_items.size()) * m_itemHeight - contentH);
    m_scrollOffset = compat::clamp(m_scrollOffset, 0.0f, maxScroll);

    const std::size_t first = (m_virtualizationEnabled && m_itemHeight > 0.0f)
        ? static_cast<std::size_t>(m_scrollOffset / m_itemHeight)
        : std::size_t{0};
    const std::size_t last = (m_virtualizationEnabled && m_itemHeight > 0.0f)
        ? (std::min)(m_items.size(), first + static_cast<std::size_t>(std::ceil(contentH / m_itemHeight)) + 2)
        : m_items.size();

    const text::FontDescriptor font = GetFont();
    const float fontLineHeight = font.GetSize() * 1.25f;

    // Render only the visible virtualized slice
    // 僅繪製視區內虛擬化切片項目
    for (const std::size_t i : compat::views::iota(first, last)) {
        const float itemY = contentY + static_cast<float>(i) * m_itemHeight - m_scrollOffset;
        if (itemY + m_itemHeight < contentY || itemY > contentY + contentH) {
            continue;
        }

        const core::Rect itemRect(contentX, itemY, contentW, m_itemHeight);
        const bool isSelected = (static_cast<std::int32_t>(i) == m_selectedIndex);
        if (isSelected) {
            dc.DrawRectangle(itemRect, m_selectionColor);
        }

        const core::Color textColor = isSelected ? m_selectionTextColor : m_foreground;
        const float textY = itemY + (m_itemHeight - fontLineHeight) * 0.5f;
        dc.DrawText(m_items[i], core::Point(contentX + 4.0f, textY), font, textColor);
    }

    dc.PopClip();
}

auto ListBox::ApplyTheme(const theme::Theme& theme) -> void {
    Control::ApplyTheme(theme);
    if (!m_hasExplicitBackground) {
        m_background = theme.Colors().surfaceBackground;
    }
    if (!m_hasExplicitBorder) {
        m_borderBrush = theme.Colors().controlBorder;
    }
    m_selectionColor = theme.Colors().accentPrimary;
    m_selectionTextColor = theme.Colors().textOnAccent;
    InvalidateVisual();
}

} // namespace controls
} // namespace cppui
