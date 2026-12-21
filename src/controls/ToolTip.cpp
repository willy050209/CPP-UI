// filepath: src/controls/ToolTip.cpp
/**
 * @file ToolTip.cpp
 * @brief Implements ToolTip visual styling and ToolTipService hover lifecycle management.
 *        實作 ToolTip 視覺樣式與 ToolTipService 懸停顯示/隱藏服務管理。
 */

#include "ui/controls/ToolTip.hpp"
#include "ui/controls/ToolTipService.hpp"
#include "ui/controls/Popup.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace cppui {
namespace controls {

namespace {

/// <summary>
/// Internal registry entry binding a ToolTip control with its backing Popup.
/// 內部登錄項目，將 ToolTip 控制項與其承載之 Popup 綁定。
/// </summary>
struct ToolTipEntry {
    std::shared_ptr<ToolTip> toolTip;
    std::shared_ptr<Popup> popup;
};

/// <summary>
/// Returns the singleton map associating UIElements with their ToolTip entries.
/// 取得關聯 UIElement 與 ToolTipEntry 之全域單例映射表。
/// </summary>
/// <returns>Reference to the tooltip registry map. / 提示登錄映射表參考。</returns>
auto GetRegistry() -> std::unordered_map<core::UIElement*, ToolTipEntry>& {
    static std::unordered_map<core::UIElement*, ToolTipEntry> s_registry;
    return s_registry;
}

} // namespace

ToolTip::ToolTip() {
    SetPadding(core::Thickness(8.0f, 4.0f, 8.0f, 4.0f));
    SetBorderThickness(core::Thickness(1.0f));
    SetCornerRadius(4.0f);
    // Tooltips must not intercept pointer hit-testing
    // 提示標籤不阻擋游標交互
    SetHitTestVisible(false);

    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    ApplyTheme(theme);
}

ToolTip::ToolTip(const compat::string_view text) : ToolTip() {
    SetContent(text);
}

auto ToolTip::ApplyTheme(const theme::Theme& theme) -> void {
    ContentControl::ApplyTheme(theme);
    SetBackground(core::Color(35, 39, 46, 240));
    SetBorderBrush(core::Color(70, 76, 88, 255));
    SetForeground(core::Color(240, 243, 246, 255));
}

auto ToolTipService::SetToolTip(core::UIElement* const element, const compat::string_view text) -> void {
    if (element == nullptr) {
        throw std::invalid_argument("ToolTipService::SetToolTip: element cannot be nullptr.");
    }
    SetToolTip(element, std::make_shared<ToolTip>(text));
}

auto ToolTipService::SetToolTip(core::UIElement* const element, std::shared_ptr<ToolTip> toolTip) -> void {
    if (element == nullptr) {
        throw std::invalid_argument("ToolTipService::SetToolTip: element cannot be nullptr.");
    }
    if (!toolTip) {
        HideToolTip(element);
        GetRegistry().erase(element);
        return;
    }

    auto popup = std::make_shared<Popup>(toolTip);
    popup->SetPlacementTarget(element);
    popup->SetPlacementMode(PlacementMode::Bottom);
    popup->SetOffset(core::Point(0.0f, 4.0f));
    popup->SetStaysOpen(false);

    GetRegistry()[element] = ToolTipEntry{ std::move(toolTip), std::move(popup) };

    element->OnPointerEntered([element](input::PointerEventArgs&) -> void {
        ShowToolTip(element);
    });
    element->OnPointerExited([element](input::PointerEventArgs&) -> void {
        HideToolTip(element);
    });
    element->AddHandler(
        input::StandardEvents::PointerPressed,
        [element](input::RoutedEventArgs&) -> void {
            HideToolTip(element);
        },
        true
    );
}

auto ToolTipService::GetToolTip(core::UIElement* const element) -> std::shared_ptr<ToolTip> {
    if (element == nullptr) {
        return nullptr;
    }
    const auto& reg = GetRegistry();
    const auto it = reg.find(element);
    if (it != reg.end()) {
        return it->second.toolTip;
    }
    return nullptr;
}

auto ToolTipService::ShowToolTip(core::UIElement* const element) -> void {
    if (element == nullptr) {
        return;
    }
    auto& reg = GetRegistry();
    const auto it = reg.find(element);
    if (it != reg.end() && it->second.popup) {
        it->second.popup->SetIsOpen(true);
    }
}

auto ToolTipService::HideToolTip(core::UIElement* const element) -> void {
    if (element == nullptr) {
        return;
    }
    auto& reg = GetRegistry();
    const auto it = reg.find(element);
    if (it != reg.end() && it->second.popup) {
        it->second.popup->SetIsOpen(false);
    }
}

} // namespace controls
} // namespace cppui
