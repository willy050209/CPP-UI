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
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace cppui {
namespace controls {

namespace {

// Service key identifying ToolTip attachments stored inside UIElement ("TLTP")
// 用於識別儲存於 UIElement 內部之提示工具附屬服務鍵值 ("TLTP")
constexpr std::uint32_t kToolTipServiceKey = 0x544C5450U;

/// <summary>
/// Internal attachment entry binding a ToolTip control with its backing Popup.
/// Closes any open popup automatically when the owning UIElement is destroyed.
/// 內部附屬項目，將 ToolTip 控制項與其承載之 Popup 綁定，於目標元件解構時自動關閉浮層。
/// </summary>
struct ToolTipEntry final {
    std::shared_ptr<ToolTip> toolTip;
    std::shared_ptr<Popup>   popup;
    bool                     handlersBound = false;

    /// <summary>
    /// Destructor closing the backing popup before releasing references.
    /// 解構子，於釋放參考前先行關閉提示浮層。
    /// </summary>
    ~ToolTipEntry() {
        if (popup) {
            popup->SetIsOpen(false);
        }
    }
};

/// <summary>
/// Retrieves the typed ToolTipEntry stored on an element, if any.
/// 取得儲存於指定元件上之 ToolTipEntry 附屬項目（若存在）。
/// </summary>
/// <param name="element">Target UI element pointer. / 目標 UI 元件指標。</param>
/// <returns>Entry shared pointer, or nullptr if absent. / 項目智慧指標，無則回傳 nullptr。</returns>
static auto GetToolTipEntry(const core::UIElement* const element) noexcept -> std::shared_ptr<ToolTipEntry> {
    if (element == nullptr) {
        return nullptr;
    }
    return std::static_pointer_cast<ToolTipEntry>(
        element->GetAttachedService(kToolTipServiceKey)
    );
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
    auto entry = GetToolTipEntry(element);
    if (!toolTip) {
        HideToolTip(element);
        if (entry) {
            entry->toolTip.reset();
            entry->popup.reset();
        }
        return;
    }

    if (entry && entry->popup) {
        entry->popup->SetIsOpen(false);
    }

    auto popup = std::make_shared<Popup>(toolTip);
    popup->SetPlacementTarget(element);
    popup->SetPlacementMode(PlacementMode::Bottom);
    popup->SetOffset(core::Point(0.0f, 4.0f));
    popup->SetStaysOpen(false);

    if (!entry) {
        entry = std::make_shared<ToolTipEntry>();
        element->SetAttachedService(kToolTipServiceKey, entry);
    }
    entry->toolTip = std::move(toolTip);
    entry->popup = std::move(popup);

    if (!entry->handlersBound) {
        entry->handlersBound = true;
        const auto token = element->GetLifetimeToken();
        element->OnPointerEntered([element, token](input::PointerEventArgs&) -> void {
            if (!token.IsAlive()) {
                return;
            }
            ShowToolTip(element);
        });
        element->OnPointerExited([element, token](input::PointerEventArgs&) -> void {
            if (!token.IsAlive()) {
                return;
            }
            HideToolTip(element);
        });
        element->AddHandler(
            input::StandardEvents::PointerPressed,
            [element, token](input::RoutedEventArgs&) -> void {
                if (!token.IsAlive()) {
                    return;
                }
                HideToolTip(element);
            },
            true
        );
    }
}

auto ToolTipService::GetToolTip(core::UIElement* const element) -> std::shared_ptr<ToolTip> {
    if (const auto entry = GetToolTipEntry(element)) {
        return entry->toolTip;
    }
    return nullptr;
}

auto ToolTipService::ShowToolTip(core::UIElement* const element) -> void {
    if (const auto entry = GetToolTipEntry(element)) {
        if (entry->popup) {
            entry->popup->SetIsOpen(true);
        }
    }
}

auto ToolTipService::HideToolTip(core::UIElement* const element) -> void {
    if (const auto entry = GetToolTipEntry(element)) {
        if (entry->popup) {
            entry->popup->SetIsOpen(false);
        }
    }
}

} // namespace controls
} // namespace cppui
