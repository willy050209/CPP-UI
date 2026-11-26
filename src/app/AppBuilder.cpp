// filepath: src/app/AppBuilder.cpp
/**
 * @file AppBuilder.cpp
 * @brief Implements AppBuilder and AppHost for dependency injection setup and application execution with fail-fast validation.
 *        實作 AppBuilder 與 AppHost，負責依賴注入組態設定與具備快速失敗驗證之應用程式啟動執行。
 */

#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include <stdexcept>
#include <utility>

namespace cppui {
namespace app {

AppHost::AppHost(std::shared_ptr<ioc::IServiceProvider> services)
    : m_services(std::move(services)) {
    // Fail-fast guard: ensure service provider is valid / 快速失敗防護：確保服務提供者不可為空
    if (!m_services) {
        throw std::invalid_argument("AppHost: services cannot be null.");
    }
    Application::SetServiceProvider(m_services);
}

auto AppHost::RunForm(std::shared_ptr<Form> form) -> std::int32_t {
    // Fail-fast guard: ensure main form is non-null / 快速失敗防護：確保主表單不可為空
    if (!form) {
        throw std::invalid_argument("AppHost::RunForm: form cannot be null.");
    }
    return Application::Run(std::move(form));
}

auto AppBuilder::UsePlatformBackend(const PlatformBackend backend) noexcept -> AppBuilder& {
    m_backend = backend;
    return *this;
}

auto AppBuilder::UseWin32() noexcept -> AppBuilder& {
    m_backend = PlatformBackend::Win32;
    return *this;
}

auto AppBuilder::UseSkia() noexcept -> AppBuilder& {
    m_backend = PlatformBackend::Skia;
    return *this;
}

auto AppBuilder::WithDiagnostics(const diagnostics::DiagnosticsOptions& options) noexcept -> AppBuilder& {
    m_diagnosticsOptions = options;
    return *this;
}

auto AppBuilder::Build() -> AppHost {
    // Propagate backend and diagnostics settings before building service provider / 在建立服務提供者前先套用平台後端與診斷組態
    Application::SetPlatformBackend(m_backend);
    diagnostics::DirtyRectTracker::Get().SetOptions(m_diagnosticsOptions);
    const auto provider = m_services.BuildServiceProvider();
    return AppHost(provider);
}

} // namespace app
} // namespace cppui
