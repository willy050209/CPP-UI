// filepath: src/controls/ContextMenu.cpp
/**
 * @file ContextMenu.cpp
 * @brief Implements ContextMenu item management, popup presentation, and ContextMenuService attachment registry.
 *        實作 ContextMenu 右鍵上下文選單項目管理、彈出呈現及 ContextMenuService 附屬服務登錄表。
 */

#include "ui/controls/ContextMenu.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/StackPanel.hpp"
#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Returns the singleton map associating UIElements with their attached ContextMenus.
/// 取得關聯 UIElement 與附屬 ContextMenu 之全域單例映射表。
/// </summary>
/// <returns>Reference to the context menu registry map. / 右鍵選單登錄映射表參考。</returns>
auto GetContextMenuRegistry() -> std::unordered_map<core::UIElement*, std::shared_ptr<ContextMenu>>& {
    static std::unordered_map<core::UIElement*, std::shared_ptr<ContextMenu>> s_registry;
    return s_registry;
}

} // namespace

ContextMenu::ContextMenu() {
    m_panel = std::make_shared<layout::StackPanel>();
    m_panel->SetOrientation(layout::Orientation::Vertical);

    auto border = std::make_shared<layout::Border>();
    border->SetBorderThickness(core::Thickness(1.0f));
    border->SetCornerRadius(4.0f);
    border->SetBackground(core::Color(38, 42, 50, 255));
    border->SetBorderBrush(core::Color(65, 72, 84, 255));
    border->SetPadding(core::Thickness(2.0f));
    border->SetChild(m_panel);

    SetContent(std::move(border));
    SetStaysOpen(false);
}

auto ContextMenu::AddMenuItem(std::shared_ptr<MenuItem> item) -> void {
    if (!item) {
        throw std::invalid_argument("ContextMenu::AddMenuItem: item cannot be nullptr.");
    }
    m_items.push_back(item);
    m_panel->AddChild(std::move(item));
}

auto ContextMenu::RemoveMenuItem(const std::shared_ptr<MenuItem>& item) -> void {
    if (!item) {
        return;
    }
    const auto it = std::ranges::find(m_items, item);
    if (it != m_items.end()) {
        m_items.erase(it);
        m_panel->RemoveChild(item);
    }
}

auto ContextMenu::ClearMenuItems() -> void {
    m_items.clear();
    m_panel->ClearChildren();
}

auto ContextMenu::GetMenuItemCount() const noexcept -> std::size_t {
    return m_items.size();
}

auto ContextMenu::GetMenuItem(const std::size_t index) const -> std::shared_ptr<MenuItem> {
    if (index >= m_items.size()) {
        return nullptr;
    }
    return m_items[index];
}

auto ContextMenu::Show(core::UIElement* const target, const core::Point relativePos) -> void {
    SetPlacementTarget(target);
    SetPlacementMode(PlacementMode::Custom);
    SetOffset(relativePos);
    SetIsOpen(true);
}

auto ContextMenu::Close() -> void {
    SetIsOpen(false);
}

auto ContextMenuService::SetContextMenu(core::UIElement* const element, std::shared_ptr<ContextMenu> menu) -> void {
    if (element == nullptr) {
        throw std::invalid_argument("ContextMenuService::SetContextMenu: element cannot be nullptr.");
    }
    if (!menu) {
        GetContextMenuRegistry().erase(element);
        return;
    }

    GetContextMenuRegistry()[element] = menu;
    const auto token = element->GetLifetimeToken();
    element->OnPointerReleased([element, menu = std::move(menu), token](input::PointerEventArgs& e) -> void {
        if (!token.IsAlive()) {
            return;
        }
        if (e.GetButton() == pal::RawMouseButton::Right) {
            menu->Show(element, e.GetPosition(element));
            e.SetHandled(true);
        }
    });
}

auto ContextMenuService::GetContextMenu(core::UIElement* const element) -> std::shared_ptr<ContextMenu> {
    if (element == nullptr) {
        return nullptr;
    }
    const auto& reg = GetContextMenuRegistry();
    const auto it = reg.find(element);
    if (it != reg.end()) {
        return it->second;
    }
    return nullptr;
}

} // namespace controls
} // namespace cppui
