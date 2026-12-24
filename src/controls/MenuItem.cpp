// filepath: src/controls/MenuItem.cpp
/**
 * @file MenuItem.cpp
 * @brief Implements MenuItem control including hover highlighting, submenu popup management, and command execution.
 *        實作 MenuItem 選單項目控制項，包含懸停反白、次級選單浮層管理與命令觸發執行。
 */

#include "ui/controls/MenuItem.hpp"
#include "compat/Compat.hpp"
#include "ui/controls/Popup.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Border.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/StackPanel.hpp"
#include "compat/Compat.hpp"
#include "ui/theme/ThemeManager.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Tail-recursive helper traversing visual ancestors to find the owning Popup.
/// 尾遞迴輔助函式：沿視覺樹祖先鏈向上搜尋所屬之 Popup。
/// </summary>
/// <param name="current">Current visual node in traversal. / 當前走訪之視覺節點。</param>
/// <returns>Found Popup pointer, or nullptr. / 找到之 Popup 指標，或 nullptr。</returns>
COMPAT_NODISCARD auto FindOwningPopup(core::Visual* const current) -> Popup* {
    if (current == nullptr) {
        return nullptr;
    }
    if (auto* const popup = dynamic_cast<Popup*>(current)) {
        return popup;
    }
    return FindOwningPopup(current->GetVisualParent());
}

} // namespace

MenuItem::MenuItem() {
    SetPadding(core::Thickness(12.0f, 5.0f, 12.0f, 5.0f));
    SetForeground(core::Color(220, 225, 235, 255));
    SetHitTestVisible(true);

    OnPointerEntered([this](input::PointerEventArgs&) -> void {
        SetHighlighted(true);
        if (HasSubmenu()) {
            OpenSubmenu();
        }
    });

    OnPointerExited([this](input::PointerEventArgs&) -> void {
        SetHighlighted(false);
    });

    OnPointerPressed([this](input::PointerEventArgs& e) -> void {
        if (HasSubmenu()) {
            OpenSubmenu();
        } else {
            TriggerClick();
        }
        e.SetHandled(true);
    });
}

MenuItem::MenuItem(const compat::string_view header) : MenuItem() {
    SetHeader(header);
}

MenuItem::~MenuItem() {
    CloseSubmenu();
}

auto MenuItem::SetHeader(const compat::string_view header) -> void {
    m_header.assign(header.data(), header.size());
    InvalidateMeasure();
    InvalidateVisual();
}

auto MenuItem::SetInputGestureText(const compat::string_view text) -> void {
    m_inputGestureText.assign(text.data(), text.size());
    InvalidateMeasure();
    InvalidateVisual();
}

auto MenuItem::SetCommand(std::shared_ptr<mvvm::ICommand> command) -> void {
    m_command = std::move(command);
}

auto MenuItem::AddMenuItem(std::shared_ptr<MenuItem> item) -> void {
    if (!item) {
        throw std::invalid_argument("MenuItem::AddMenuItem: item cannot be nullptr.");
    }
    m_submenuItems.push_back(std::move(item));
}

auto MenuItem::RemoveMenuItem(const std::shared_ptr<MenuItem>& item) -> void {
    if (!item) {
        return;
    }
    const auto it = compat::ranges::find(m_submenuItems, item);
    if (it != m_submenuItems.end()) {
        m_submenuItems.erase(it);
    }
}

auto MenuItem::SetHighlighted(const bool value) -> void {
    if (m_isHighlighted != value) {
        m_isHighlighted = value;
        InvalidateVisual();
    }
}

auto MenuItem::OpenSubmenu() -> void {
    if (!HasSubmenu()) {
        return;
    }

    if (!m_submenuPopup) {
        auto panel = std::make_shared<layout::StackPanel>();
        panel->SetOrientation(layout::Orientation::Vertical);
        for (const auto& sub : m_submenuItems) {
            panel->AddChild(sub);
        }

        auto border = std::make_shared<layout::Border>();
        border->SetBorderThickness(core::Thickness(1.0f));
        border->SetCornerRadius(4.0f);
        border->SetBackground(core::Color(38, 42, 50, 255));
        border->SetBorderBrush(core::Color(65, 72, 84, 255));
        border->SetPadding(core::Thickness(2.0f));
        border->SetChild(std::move(panel));

        m_submenuPopup = std::make_shared<Popup>(std::move(border));
        m_submenuPopup->SetPlacementTarget(this);
        m_submenuPopup->SetPlacementMode(PlacementMode::Right);
        m_submenuPopup->SetStaysOpen(false);
    }

    m_submenuPopup->SetIsOpen(true);
}

auto MenuItem::CloseSubmenu() -> void {
    if (m_submenuPopup && m_submenuPopup->IsOpen()) {
        m_submenuPopup->Close();
    }
}

auto MenuItem::AddClickHandler(ClickHandler handler) -> void {
    if (handler) {
        m_clickHandlers.push_back(std::move(handler));
    }
}

auto MenuItem::TriggerClick() -> void {
    for (const auto& handler : m_clickHandlers) {
        if (handler) {
            handler(*this);
        }
    }

    if (m_command) {
        m_command->Execute();
    }

    // Close the enclosing top-level Popup after clicking a leaf menu item
    // 點擊葉節點項目後關閉頂層所屬 Popup
    if (Popup* const popup = FindOwningPopup(this)) {
        popup->Close();
    }
}

auto MenuItem::MeasureOverride([[maybe_unused]] const core::Size availableSize) -> core::Size {
    const float textWidth = static_cast<float>(m_header.size() * 9);
    const float gestureWidth = static_cast<float>(m_inputGestureText.size() * 8);
    const float totalWidth = textWidth + gestureWidth + m_padding.left + m_padding.right + (HasSubmenu() ? 24.0f : 16.0f);
    constexpr float minWidth = 140.0f;
    return core::Size((std::max)(minWidth, totalWidth), 28.0f);
}

auto MenuItem::OnRender(rendering::DrawingContext& dc) -> void {
    const core::Rect rect(0.0f, 0.0f, m_visualBounds.width, m_visualBounds.height);

    if (m_isHighlighted) {
        // Draw highlighted selection background
        // 反白背景繪製
        dc.DrawRectangle(rect, core::Color(65, 105, 175, 255));
    }

    const text::FontDescriptor font = GetFont();

    // Render header label
    // 標題文字
    if (!m_header.empty()) {
        dc.DrawText(m_header, core::Point(m_padding.left, m_padding.top + 2.0f), font, m_foreground);
    }

    // Render shortcut gesture text
    // 快捷鍵文字
    if (!m_inputGestureText.empty()) {
        const float gestureX = m_visualBounds.width - m_padding.right - static_cast<float>(m_inputGestureText.size() * 8) - (HasSubmenu() ? 16.0f : 0.0f);
        dc.DrawText(m_inputGestureText, core::Point(gestureX, m_padding.top + 2.0f), font, core::Color(150, 160, 175, 255));
    }

    // Render submenu indicator arrow
    // 次級選單箭頭標記
    if (HasSubmenu()) {
        const float arrowX = m_visualBounds.width - m_padding.right - 8.0f;
        dc.DrawText(">", core::Point(arrowX, m_padding.top + 2.0f), font, m_foreground);
    }
}

} // namespace controls
} // namespace cppui
