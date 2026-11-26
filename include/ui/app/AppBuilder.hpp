// filepath: include/ui/app/AppBuilder.hpp
/**
 * @file AppBuilder.hpp
 * @brief Declares the modern fluent AppBuilder and AppHost for dependency injection configuration and application host bootstrapping.
 *        宣告現代化流式 AppBuilder 與 AppHost，用於依賴注入組態與應用程式宿主引導啟動。
 */

#pragma once

#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "compat/Compat.hpp"
#include "Form.hpp"
#include "PlatformBackend.hpp"
#include "ui/ioc/ServiceCollection.hpp"
#include "ui/diagnostics/DiagnosticsOptions.hpp"

namespace cppui {
namespace app {

/// <summary>
/// Application Host encapsulating the built IoC container and application run orchestration.
/// 應用程式 Host 宿主 (AppHost)，封裝已構建完成之 IoC 容器與應用程式運行調度。
/// </summary>
class AppHost {
public:
    /// <summary>
    /// Constructs an AppHost instance with the configured service provider.
    /// 建構 AppHost 實例。
    /// </summary>
    /// <param name="services">Configured service provider; must not be nullptr. / 已建構之服務提供者，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when services is nullptr. / 當 services 為 nullptr 時擲出。</exception>
    explicit AppHost(std::shared_ptr<ioc::IServiceProvider> services);

    /// <summary>
    /// Destroys the AppHost instance.
    /// 解構 AppHost 實例。
    /// </summary>
    ~AppHost() = default;

    /// <summary>
    /// Gets the IoC service provider.
    /// 取得 IoC 服務提供者。
    /// </summary>
    /// <returns>Service provider shared pointer. / 服務提供者智慧指標。</returns>
    COMPAT_NODISCARD auto Services() const noexcept -> std::shared_ptr<ioc::IServiceProvider> {
        return m_services;
    }

    /// <summary>
    /// Resolves the target Form type from the IoC container and runs the application, or default-constructs it if unregistered.
    /// 從 IoC 容器解析指定 Form 型別並啟動應用程式；若未於容器中註冊則嘗試以無引數建構實例。
    /// </summary>
    /// <typeparam name="TForm">Target Form type. / 目標 Form 型別。</typeparam>
    /// <typeparam name="Args">Optional empty parameter pack constrained by requires. / 受 requires 約束之空參數包。</typeparam>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    template <typename TForm, typename... Args>
        requires (sizeof...(Args) == 0)
    auto Run() -> std::int32_t {
        std::shared_ptr<TForm> form = nullptr;
        if (m_services) {
            form = m_services->GetService<TForm>();
        }
        if (!form) {
            form = CreateDefaultForm<TForm>();
        }
        return RunForm(form);
    }

    /// <summary>
    /// Constructs the specified Form type with forwarded arguments and runs the application.
    /// 以傳入引數建構指定 Form 型別並啟動應用程式。
    /// </summary>
    /// <typeparam name="TForm">Target Form type. / 目標 Form 型別。</typeparam>
    /// <typeparam name="Arg1">First constructor argument type. / 第一個建構子引數型別。</typeparam>
    /// <typeparam name="RestArgs">Remaining constructor argument types. / 其餘建構子引數型別。</typeparam>
    /// <param name="arg1">First constructor argument. / 第一個建構子引數。</param>
    /// <param name="restArgs">Remaining constructor arguments. / 其餘建構子引數。</param>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    template <typename TForm, typename Arg1, typename... RestArgs>
    auto Run(Arg1&& arg1, RestArgs&&... restArgs) -> std::int32_t {
        std::shared_ptr<TForm> form = CreateConstructedForm<TForm>(
            std::forward<Arg1>(arg1), std::forward<RestArgs>(restArgs)...
        );
        return RunForm(form);
    }

    /// <summary>
    /// Starts the application with the provided Form instance.
    /// 啟動指定表單實例。
    /// </summary>
    /// <param name="form">Main form to launch; must not be nullptr. / 待啟動之主表單，不可為 nullptr。</param>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    /// <exception cref="std::invalid_argument">Thrown when form is nullptr. / 當 form 為 nullptr 時擲出。</exception>
    auto Run(std::shared_ptr<Form> form) -> std::int32_t {
        return RunForm(std::move(form));
    }

private:
    /// <summary>
    /// Creates a default-constructed form if TForm is default constructible, otherwise returns nullptr.
    /// 若 TForm 支援預設建構則建立實例，否則傳回 nullptr。
    /// </summary>
    template <typename TForm>
    static auto CreateDefaultForm() -> std::shared_ptr<TForm> {
        if constexpr (std::is_default_constructible_v<TForm>) {
            return std::make_shared<TForm>();
        } else {
            return nullptr;
        }
    }

    /// <summary>
    /// Creates a form constructed with the given arguments if constructible, otherwise returns nullptr.
    /// 若 TForm 可使用指定引數建構則建立實例，否則傳回 nullptr。
    /// </summary>
    template <typename TForm, typename... Args>
    static auto CreateConstructedForm(Args&&... args) -> std::shared_ptr<TForm> {
        if constexpr (std::is_constructible_v<TForm, Args...>) {
            return std::make_shared<TForm>(std::forward<Args>(args)...);
        } else {
            return nullptr;
        }
    }

    /// <summary>
    /// Validates and launches the given main form.
    /// 驗證並啟動指定主表單。
    /// </summary>
    /// <param name="form">Main form pointer; must not be nullptr. / 主表單指標，不可為 nullptr。</param>
    /// <returns>Application exit code. / 應用程式退出代碼。</returns>
    auto RunForm(std::shared_ptr<Form> form) -> std::int32_t;

    // Built IoC service provider / 已構建之 IoC 服務提供者
    std::shared_ptr<ioc::IServiceProvider> m_services;
};

/// <summary>
/// Modern fluent application builder supporting dependency service configuration and host initialization (aligned with .NET Host.CreateApplicationBuilder).
/// 現代化應用程式建構器 (AppBuilder)，支援鏈式配置依賴服務與初始化 Host (對標 .NET Host.CreateApplicationBuilder)。
/// </summary>
class AppBuilder {
public:
    /// <summary>
    /// Default constructs an AppBuilder instance.
    /// 預設建構 AppBuilder 實例。
    /// </summary>
    AppBuilder() = default;

    /// <summary>
    /// Destroys the AppBuilder instance.
    /// 解構 AppBuilder 實例。
    /// </summary>
    ~AppBuilder() = default;

    /// <summary>
    /// Gets the service collection for dependency injection registration.
    /// 取得服務註冊集合以進行依賴注入。
    /// </summary>
    /// <returns>Reference to ServiceCollection. / ServiceCollection 引用。</returns>
    COMPAT_NODISCARD auto Services() noexcept -> ioc::ServiceCollection& {
        return m_services;
    }

    /// <summary>
    /// Configures the rendering and window platform backend.
    /// 設定渲染實作平台後端。
    /// </summary>
    /// <param name="backend">PlatformBackend enumeration value. / PlatformBackend 列舉值。</param>
    /// <returns>Reference to this AppBuilder for fluent chaining. / AppBuilder 引用支援鏈式調用。</returns>
    auto UsePlatformBackend(PlatformBackend backend) noexcept -> AppBuilder&;

    /// <summary>
    /// Switches to the Win32 native / software rendering backend.
    /// 切換為 Win32 原生/軟體渲染後端。
    /// </summary>
    /// <returns>Reference to this AppBuilder for fluent chaining. / AppBuilder 引用支援鏈式調用。</returns>
    auto UseWin32() noexcept -> AppBuilder&;

    /// <summary>
    /// Switches to the Skia vector graphics rendering backend.
    /// 切換為 Skia 向量繪圖渲染後端。
    /// </summary>
    /// <returns>Reference to this AppBuilder for fluent chaining. / AppBuilder 引用支援鏈式調用。</returns>
    auto UseSkia() noexcept -> AppBuilder&;

    /// <summary>
    /// Configures global runtime diagnostics options (Dirty Rect highlights, FPS counter, Visual Tree Inspector).
    /// 配置全域執行期診斷選項 (Dirty Rect 高亮、FPS 計數器、Visual Tree Inspector)。
    /// </summary>
    /// <param name="options">Diagnostics options struct. / 診斷選項結構。</param>
    /// <returns>Reference to this AppBuilder for fluent chaining. / AppBuilder 引用支援鏈式調用。</returns>
    auto WithDiagnostics(const diagnostics::DiagnosticsOptions& options) noexcept -> AppBuilder&;

    /// <summary>
    /// Builds the configured application host.
    /// 構建應用程式宿主。
    /// </summary>
    /// <returns>AppHost instance. / AppHost 實例。</returns>
    COMPAT_NODISCARD auto Build() -> AppHost;

private:
    // Dependency injection service collection / 依賴注入服務集合
    ioc::ServiceCollection m_services;
    // Selected platform backend / 選取之平台後端
    PlatformBackend m_backend{PlatformBackend::Win32};
    // Runtime diagnostics configuration / 執行期診斷選項
    diagnostics::DiagnosticsOptions m_diagnosticsOptions;
};

} // namespace app
} // namespace cppui
