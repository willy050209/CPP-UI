// filepath: src/app/Page.cpp
/**
 * @file Page.cpp
 * @brief Implements the decoupled Page base class, Pimpl state, host binding,
 *        and void single-shot result settlement lifecycle.
 *        實作解耦 Page 基底類別、Pimpl 狀態、宿主綁定與無返回值單次結算生命週期。
 */

#include "ui/app/Page.hpp"
#include "ui/theme/Theme.hpp"
#include "ui/theme/ThemeManager.hpp"
#include <string>
#include <utility>

namespace cppui {
namespace app {

struct Page::Impl final {
    std::string title{};
    core::Size preferredSize{ 0.0f, 0.0f };
    Navigator* navigator = nullptr;
    Form* hostForm = nullptr;
    DismissHandler onDismiss{};
    std::shared_ptr<detail::ResultSettlement<void>> voidSettlement;
    bool isActive = false;
    bool dismissInProgress = false;
};

Page::Page()
    : m_impl(std::make_unique<Impl>()) {
    SetPadding(core::Thickness(0.0f));
    const auto& theme = theme::ThemeManager::Get().GetCurrentTheme();
    SetBackground(theme.Colors().windowBackground);
    m_hasExplicitBackground = false;
}

Page::~Page() {
    SettleCancelled();
}

auto Page::GetTitle() const noexcept -> compat::string_view {
    return m_impl->title;
}

auto Page::SetTitle(const compat::string_view title) -> void {
    m_impl->title.assign(title.data(), title.size());
}

auto Page::GetPreferredSize() const noexcept -> core::Size {
    return m_impl->preferredSize;
}

auto Page::SetPreferredSize(const core::Size size) noexcept -> void {
    m_impl->preferredSize = core::Size(
        size.width > 0.0f ? size.width : 0.0f,
        size.height > 0.0f ? size.height : 0.0f
    );
}

auto Page::SetPreferredSize(const float width, const float height) noexcept -> void {
    SetPreferredSize(core::Size(width, height));
}

auto Page::GetNavigator() const noexcept -> Navigator* {
    return m_impl->navigator;
}

auto Page::GetHostForm() const noexcept -> Form* {
    return m_impl->hostForm;
}

auto Page::IsActive() const noexcept -> bool {
    return m_impl->isActive;
}

auto Page::OnNavigatedTo([[maybe_unused]] const NavigationContext& context) -> void {}

auto Page::OnNavigatingFrom([[maybe_unused]] NavigatingFromEventArgs& e) -> void {}

auto Page::OnNavigatedFrom([[maybe_unused]] const NavigationContext& context) -> void {}

auto Page::Cancel() -> void {
    SettleCancelled();
    TriggerDismiss(false);
}

auto Page::RequestClose() -> void {
    Cancel();
}

auto Page::IsDismissInProgress() const noexcept -> bool {
    return m_impl->dismissInProgress;
}

auto Page::HasPendingResult() const noexcept -> bool {
    return m_impl->voidSettlement != nullptr && !m_impl->voidSettlement->IsSettled();
}

auto Page::SettleCancelled() -> void {
    if (m_impl->voidSettlement) {
        (void)m_impl->voidSettlement->Settle(false);
    }
}

auto Page::SettleVoidCompleted() -> void {
    if (m_impl->voidSettlement) {
        (void)m_impl->voidSettlement->Settle(true);
    }
    TriggerDismiss(true);
}

auto Page::TriggerDismiss(const bool completed) -> void {
    if (m_impl->dismissInProgress) {
        return;
    }
    DismissHandler callback = m_impl->onDismiss;
    if (!callback) {
        return;
    }
    m_impl->dismissInProgress = true;
    const core::LifetimeToken aliveToken = GetLifetimeToken();
    callback(completed);
    if (aliveToken.IsAlive()) {
        m_impl->dismissInProgress = false;
    }
}

auto Page::AttachHost(Navigator* const navigator, Form* const hostForm, DismissHandler onDismiss) -> void {
    m_impl->navigator = navigator;
    m_impl->hostForm = hostForm;
    m_impl->onDismiss = std::move(onDismiss);
    m_impl->isActive = true;
    m_impl->dismissInProgress = false;
}

auto Page::DetachHost() noexcept -> void {
    m_impl->navigator = nullptr;
    m_impl->hostForm = nullptr;
    m_impl->onDismiss = nullptr;
    m_impl->isActive = false;
    m_impl->dismissInProgress = false;
}

auto Page::BindVoidSettlement(std::shared_ptr<detail::ResultSettlement<void>> settlement) -> void {
    m_impl->voidSettlement = std::move(settlement);
}

} // namespace app
} // namespace cppui
