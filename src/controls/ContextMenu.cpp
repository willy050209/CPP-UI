// filepath: src/controls/ContextMenu.cpp
/**
 * @file ContextMenu.cpp
 * @brief Implements ContextMenu item management, popup presentation, and ContextMenuService attachment registry.
 *        實作 ContextMenu 右鍵上下文選單項目管理、彈出呈現及 ContextMenuService 附屬服務登錄表。
 */

#include "ui/controls/ContextMenu.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/Border.hpp"
#include "compat/Compat.hpp"
#include "ui/layout/StackPanel.hpp"
#include "compat/Compat.hpp"
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

// Service key identifying ContextMenu attachments stored inside UIElement ("CMNU")
// 用於識別儲存於 UIElement 內部之右鍵選單附屬服務鍵值 ("CMNU")
constexpr std::uint32_t kContextMenuServiceKey = 0x434D4E55U;

// Lifetime-bound context menu attachment state owned by the target UIElement
// 由目標 UIElement 擁有生命週期之右鍵選單附屬狀態
struct ContextMenuAttachment final {
    std::shared_ptr<ContextMenu> menu;
    bool                         handlerBound = false;
};

/// <summary>
/// Retrieves the typed ContextMenuAttachment stored on an element, if any.
/// 取得儲存於指定元件上之 ContextMenuAttachment 附屬項目（若存在）。
/// </summary>
/// <param name="element">Target UI element pointer. / 目標 UI 元件指標。</param>
/// <returns>Attachment shared pointer, or nullptr if absent. / 附屬狀態智慧指標，無則回傳 nullptr。</returns>
static auto GetContextMenuAttachment(const core::UIElement* const element) noexcept -> std::shared_ptr<ContextMenuAttachment> {
    if (element == nullptr) {
        return nullptr;
    }
    return std::static_pointer_cast<ContextMenuAttachment>(
        element->GetAttachedService(kContextMenuServiceKey)
    );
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
    const auto it = compat::ranges::find(m_items, item);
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
    auto attachment = GetContextMenuAttachment(element);
    if (!menu) {
        if (attachment) {
            attachment->menu.reset();
        }
        return;
    }

    if (!attachment) {
        attachment = std::make_shared<ContextMenuAttachment>();
        element->SetAttachedService(kContextMenuServiceKey, attachment);
    }
    attachment->menu = std::move(menu);

    if (!attachment->handlerBound) {
        attachment->handlerBound = true;
        const auto token = element->GetLifetimeToken();
        element->OnPointerReleased([element, token](input::PointerEventArgs& e) -> void {
            if (!token.IsAlive()) {
                return;
            }
            if (e.GetButton() == pal::RawMouseButton::Right) {
                if (const auto currentMenu = GetContextMenu(element)) {
                    currentMenu->Show(element, e.GetPosition(element));
                    e.SetHandled(true);
                }
            }
        });
    }
}

auto ContextMenuService::GetContextMenu(core::UIElement* const element) -> std::shared_ptr<ContextMenu> {
    if (const auto attachment = GetContextMenuAttachment(element)) {
        return attachment->menu;
    }
    return nullptr;
}

} // namespace controls
} // namespace cppui
