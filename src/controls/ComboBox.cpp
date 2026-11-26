// filepath: src/controls/ComboBox.cpp
/**
 * @file ComboBox.cpp
 * @brief Implements ComboBox item management, popup dropdown synchronization, and rendering.
 *        實作 ComboBox 下拉選單控制項之項目管理、浮層同步與視覺繪製。
 */

#include "ui/controls/ComboBox.hpp"
#include "ui/controls/MenuItem.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/StackPanel.hpp"
#include <algorithm>
#include <cstddef>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

ComboBox::ComboBox() {
    SetHitTestVisible(true);
    SetPadding(core::Thickness(10.0f, 4.0f, 10.0f, 4.0f));
    SetBorderThickness(core::Thickness(1.0f));
    SetCornerRadius(4.0f);
    SetBackground(core::Color(42, 46, 54, 255));
    SetBorderBrush(core::Color(72, 80, 94, 255));
    SetForeground(core::Color(230, 235, 245, 255));

    m_dropdownPanel = std::make_shared<layout::StackPanel>();
    m_dropdownPanel->SetOrientation(layout::Orientation::Vertical);

    auto border = std::make_shared<layout::Border>();
    border->SetBorderThickness(core::Thickness(1.0f));
    border->SetCornerRadius(4.0f);
    border->SetBackground(core::Color(36, 40, 48, 255));
    border->SetBorderBrush(core::Color(75, 85, 100, 255));
    border->SetPadding(core::Thickness(2.0f));
    border->SetChild(m_dropdownPanel);

    m_dropdownPopup = std::make_shared<Popup>(std::move(border));
    m_dropdownPopup->SetPlacementTarget(this);
    m_dropdownPopup->SetPlacementMode(PlacementMode::Bottom);
    m_dropdownPopup->SetStaysOpen(false);

    OnPointerEntered([this](input::PointerEventArgs&) -> void {
        m_isHovered = true;
        InvalidateVisual();
    });

    OnPointerExited([this](input::PointerEventArgs&) -> void {
        m_isHovered = false;
        InvalidateVisual();
    });

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        SetIsDropDownOpen(!IsDropDownOpen());
        e.SetHandled(true);
    });
}

ComboBox::~ComboBox() {
    if (m_dropdownPopup && m_dropdownPopup->IsOpen()) {
        m_dropdownPopup->Close();
    }
}

auto ComboBox::AddItem(const compat::string_view text) -> void {
    m_items.emplace_back(text.data(), text.size());
    if (m_selectedIndex == -1 && !m_items.empty()) {
        m_selectedIndex = 0;
    }
    RebuildDropdownItems();
    InvalidateMeasure();
    InvalidateVisual();
}

auto ComboBox::InsertItem(const std::size_t index, const compat::string_view text) -> void {
    const std::size_t clampedIndex = (std::min)(index, m_items.size());
    m_items.emplace(m_items.begin() + static_cast<std::ptrdiff_t>(clampedIndex), text.data(), text.size());
    if (m_selectedIndex == -1 && !m_items.empty()) {
        m_selectedIndex = 0;
    }
    RebuildDropdownItems();
    InvalidateMeasure();
    InvalidateVisual();
}

auto ComboBox::RemoveItem(const std::size_t index) -> void {
    if (index >= m_items.size()) {
        return;
    }
    m_items.erase(m_items.begin() + static_cast<std::ptrdiff_t>(index));
    if (m_selectedIndex >= static_cast<std::int32_t>(m_items.size())) {
        m_selectedIndex = static_cast<std::int32_t>(m_items.size()) - 1;
    }
    RebuildDropdownItems();
    InvalidateMeasure();
    InvalidateVisual();
}

auto ComboBox::ClearItems() -> void {
    m_items.clear();
    m_selectedIndex = -1;
    RebuildDropdownItems();
    InvalidateMeasure();
    InvalidateVisual();
}

auto ComboBox::GetItem(const std::size_t index) const -> compat::string_view {
    if (index >= m_items.size()) {
        return {};
    }
    return m_items[index];
}

auto ComboBox::SetSelectedIndex(const std::int32_t index) -> void {
    if (index < -1 || (index >= 0 && static_cast<std::size_t>(index) >= m_items.size())) {
        return;
    }
    if (m_selectedIndex != index) {
        m_selectedIndex = index;
        InvalidateVisual();
        for (const auto& handler : m_selectionHandlers) {
            if (handler) {
                handler(*this, m_selectedIndex);
            }
        }
    }
}

auto ComboBox::GetSelectedItem() const -> compat::string_view {
    if (m_selectedIndex >= 0 && static_cast<std::size_t>(m_selectedIndex) < m_items.size()) {
        return m_items[static_cast<std::size_t>(m_selectedIndex)];
    }
    return {};
}

auto ComboBox::IsDropDownOpen() const noexcept -> bool {
    return m_dropdownPopup && m_dropdownPopup->IsOpen();
}

auto ComboBox::SetIsDropDownOpen(const bool open) -> void {
    if (!m_dropdownPopup) {
        return;
    }
    if (m_dropdownPopup->IsOpen() != open) {
        if (open) {
            RebuildDropdownItems();
            const float minWidth = (std::max)(m_visualBounds.width, 140.0f);
            m_dropdownPopup->SetWidth(minWidth);
        }
        m_dropdownPopup->SetIsOpen(open);
        InvalidateVisual();
    }
}

auto ComboBox::AddSelectionChangedHandler(SelectionChangedHandler handler) -> void {
    if (handler) {
        m_selectionHandlers.push_back(std::move(handler));
    }
}

auto ComboBox::RebuildDropdownItems() -> void {
    if (!m_dropdownPanel) {
        return;
    }
    m_dropdownPanel->ClearChildren();

    const auto token = GetLifetimeToken();
    for (const std::size_t i : std::views::iota(std::size_t{0}, m_items.size())) {
        auto item = std::make_shared<MenuItem>(m_items[i]);
        const std::int32_t idx = static_cast<std::int32_t>(i);
        item->AddClickHandler([this, idx, token](MenuItem&) -> void {
            if (!token.IsAlive()) {
                return;
            }
            SetSelectedIndex(idx);
            SetIsDropDownOpen(false);
        });
        m_dropdownPanel->AddChild(std::move(item));
    }
}

auto ComboBox::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    const float w = GetWidth() > 0.0f ? GetWidth() : 140.0f;
    const float h = GetHeight() > 0.0f ? GetHeight() : 30.0f;
    return core::Size(w, h);
}

auto ComboBox::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect rect(0.0f, 0.0f, m_visualBounds.width, m_visualBounds.height);

    // Draw background and border
    // 框體底色與邊框
    dc.DrawRectangle(rect, m_background);
    const core::Color borderColor = m_isHovered ? core::Color(100, 140, 210, 255) : m_borderBrush;
    if (borderColor.a > 0 && m_borderThickness.top > 0.0f) {
        dc.DrawLine(core::Point(rect.x, rect.y), core::Point(rect.Right(), rect.y), borderColor, m_borderThickness.top);
        dc.DrawLine(core::Point(rect.x, rect.Bottom()), core::Point(rect.Right(), rect.Bottom()), borderColor, m_borderThickness.bottom);
        dc.DrawLine(core::Point(rect.x, rect.y), core::Point(rect.x, rect.Bottom()), borderColor, m_borderThickness.left);
        dc.DrawLine(core::Point(rect.Right(), rect.y), core::Point(rect.Right(), rect.Bottom()), borderColor, m_borderThickness.right);
    }

    const text::FontDescriptor font = GetFont();

    // Render currently selected item text or placeholder
    // 當前選中文字
    const compat::string_view selected = GetSelectedItem();
    if (!selected.empty()) {
        dc.DrawText(selected, core::Point(m_padding.left, m_padding.top + 2.0f), font, m_foreground);
    } else {
        dc.DrawText("(Select...)", core::Point(m_padding.left, m_padding.top + 2.0f), font, core::Color(140, 150, 165, 255));
    }

    // Render dropdown indicator glyph
    // 下拉倒三角箭頭標記
    const float arrowX = m_visualBounds.width - m_padding.right - 10.0f;
    dc.DrawText("v", core::Point(arrowX, m_padding.top + 2.0f), font, m_foreground);
}

} // namespace controls
} // namespace cppui
