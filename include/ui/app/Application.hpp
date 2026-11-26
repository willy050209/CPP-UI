// filepath: include/ui/app/Application.hpp
/**
 * @file Application.hpp
 * @brief Declares the central Application static hub for lifecycle management, message dispatching, thread marshalling, and IoC service resolution.
 *        宣告現代化應用程式靜態中樞 (Application)，提供全域生命週期管理、訊息泵調度、跨執行緒派送與 IoC 服務解析。
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "compat/Compat.hpp"
#include "Form.hpp"
#include "PlatformBackend.hpp"
#include "Dispatcher.hpp"
#include "ui/core/Exceptions.hpp"
#include "ui/ioc/IServiceProvider.hpp"

namespace cppui {
namespace app {

class AppBuilder;

/// <summary>
/// Application shutdown policy (aligned with WPF ShutdownMode).
/// 應用程式終止策略 (對標 WPF ShutdownMode)。
/// </summary>
enum class ShutdownMode {
    OnMainWindowClose, // Shut down when the main window closes (WinForms default) / 主表單關閉時終止應用程式 (WinForms 預設)
    OnLastWindowClose, // Shut down when all open windows have closed (WPF default) / 所有開啟表單皆關閉時終止 (WPF 預設)
    OnExplicitShutdown // Shut down only when Application::Exit() is explicitly called / 僅在顯式呼叫 Application::Exit() 時終止
};

/// <summary>
/// Sealed static hub for global application lifecycle management, message pump dispatching, state queries, and IoC mediation.
/// 現代化應用程式靜態中樞 (Application)，提供全域應用程式生命週期管理、訊息泵調度、全域狀態查詢與 IoC 依賴注入中繼。
/// 此類別為密封類別，不可繼承，所有功能皆透過靜態方法與屬性存取。
/// </summary>
class Application final {
public:
    Application() = delete;
    ~Application() = delete;
    Application(const Application&) = delete;
    auto operator=(const Application&) -> Application& = delete;
    Application(Application&&) = delete;
    auto operator=(Application&&) -> Application& = delete;

    // --- Message Loop and Startup / 訊息泵循環與啟動 ---

    /// <summary>
    /// Starts the application message loop without a main window (Headless mode).
    /// 啟動無主視窗之應用程式訊息循環 (Headless 模式)。
    /// </summary>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    static auto Run() -> std::int32_t;

    /// <summary>
    /// Takes ownership of a raw Form pointer (safely wrapped into shared_ptr) and starts the main message loop.
    /// 接管 raw 指標並啟動主表單訊息循環 (自動安全轉換為 shared_ptr，防洩漏)。
    /// </summary>
    /// <param name="mainForm">Raw pointer to main form; must not be nullptr. / 主表單 raw 指標，嚴禁傳入 nullptr。</param>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    /// <exception cref="std::invalid_argument">Thrown when mainForm is nullptr. / 當 mainForm 為 nullptr 時擲出。</exception>
    static auto Run(Form* mainForm) -> std::int32_t;

    /// <summary>
    /// Starts the main form message loop with a shared pointer.
    /// 以智慧指標啟動主表單訊息循環。
    /// </summary>
    /// <param name="mainForm">Shared pointer to main form; must not be nullptr. / 主表單智慧指標，嚴禁傳入 nullptr。</param>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    /// <exception cref="std::invalid_argument">Thrown when mainForm is nullptr. / 當 mainForm 為 nullptr 時擲出。</exception>
    static auto Run(std::shared_ptr<Form> mainForm) -> std::int32_t;

    /// <summary>
    /// Convenience template that constructs the specified Form type in-place and starts the message loop.
    /// 便捷樣板：原地建構指定 Form 型別並啟動訊息循環。
    /// </summary>
    /// <typeparam name="TForm">Form type derived from Form. / 衍生自 Form 之表單型別。</typeparam>
    /// <typeparam name="Args">Constructor argument types. / 建構子引數型別包。</typeparam>
    /// <param name="args">Form constructor arguments. / 表單建構子引數。</param>
    /// <returns>Application exit code. / 應用程式退出代碼 (Exit Code)。</returns>
    template<typename TForm, typename... Args>
    static auto Run(Args&&... args) -> std::int32_t {
        auto form = std::make_shared<TForm>(std::forward<Args>(args)...);
        return Run(form);
    }

    // --- Message Loop Termination and Exit / 訊息泵終止與退出 ---

    /// <summary>
    /// Requests exiting the application message pump and closes all open forms.
    /// 請求退出應用程式訊息泵並關閉所有開啟表單。
    /// </summary>
    static auto Exit() -> void;

    /// <summary>
    /// Exits the current thread message pump.
    /// 退出當前執行緒訊息泵。
    /// </summary>
    static auto ExitThread() -> void;

    /// <summary>
    /// Processes pending events in the message queue non-blockingly to keep the UI responsive.
    /// 非阻塞處理當前訊息佇列中的待處理事件，維持 UI 即時響應。
    /// </summary>
    static auto DoEvents() -> void;

    // --- State and Form Queries / 狀態與表單查詢 ---

    /// <summary>
    /// Queries whether the application is currently running in the message loop.
    /// 查詢應用程式是否正運行於訊息循環中。
    /// </summary>
    /// <returns>True if running; otherwise false. / 若正運行中傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto IsRunning() noexcept -> bool;

    /// <summary>
    /// Gets the currently focused active form.
    /// 取得當前處於焦點之作用中表單。
    /// </summary>
    /// <returns>Shared pointer to the active form, or nullptr if none. / 作用中表單之 shared_ptr，若無則傳回 nullptr。</returns>
    COMPAT_NODISCARD static auto GetActiveForm() noexcept -> std::shared_ptr<Form>;

    /// <summary>
    /// Gets a list of all currently open forms.
    /// 取得目前所有已開啟之表單列表。
    /// </summary>
    /// <returns>Vector of open forms. / 所有已開啟表單之 vector 清單。</returns>
    COMPAT_NODISCARD static auto GetOpenForms() -> std::vector<std::shared_ptr<Form>>;

    /// <summary>
    /// Gets the current application shutdown mode.
    /// 取得當前應用程式終止模式。
    /// </summary>
    /// <returns>ShutdownMode enumeration value. / ShutdownMode 列舉值。</returns>
    COMPAT_NODISCARD static auto GetShutdownMode() noexcept -> ShutdownMode;

    /// <summary>
    /// Sets the application shutdown mode.
    /// 設定應用程式終止模式。
    /// </summary>
    /// <param name="mode">ShutdownMode enumeration value. / ShutdownMode 列舉值。</param>
    static auto SetShutdownMode(ShutdownMode mode) noexcept -> void;

    // --- Platform / Rendering Backend Selection / 實作平台 / 渲染後端選擇 ---

    /// <summary>
    /// Gets the configured graphics rendering and window platform backend.
    /// 取得當前配置之圖形渲染與視窗平台後端。
    /// </summary>
    /// <returns>PlatformBackend enumeration value. / PlatformBackend 列舉值。</returns>
    COMPAT_NODISCARD static auto GetPlatformBackend() noexcept -> PlatformBackend;

    /// <summary>
    /// Sets the graphics rendering and window platform backend (Win32 / Skia).
    /// 設定圖形渲染與視窗平台後端 (Win32 / Skia)。
    /// </summary>
    /// <param name="backend">PlatformBackend enumeration value. / PlatformBackend 列舉值。</param>
    static auto SetPlatformBackend(PlatformBackend backend) noexcept -> void;

    // --- Asynchronous Dispatching and Wake-Up / 非同步事件調度與喚醒 (Dispatcher) ---

    /// <summary>
    /// Posts an asynchronous action to run on the UI thread (aligned with WPF Dispatcher.InvokeAsync / Post).
    /// 將非同步任務投遞至 UI 執行緒執行 (對標 WPF Dispatcher.InvokeAsync / Post)。
    /// </summary>
    /// <param name="action">Callback task to enqueue; must not be empty. / 待排隊執行的任務回呼，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    static auto Post(std::function<void()> action) -> void;

    /// <summary>
    /// Posts a LifetimeToken-guarded asynchronous action to run on the UI thread.
    /// If the token has expired at execution time, the task is discarded to prevent Use-After-Free.
    /// 將受生命週期權杖保護之非同步任務投遞至 UI 執行緒執行；若執行時權杖已失效則自動捨棄以防範 Use-After-Free。
    /// </summary>
    /// <param name="token">Lifetime guard token. / 生命週期權杖。</param>
    /// <param name="action">Callback task to enqueue; must not be empty. / 待排隊執行的任務回呼，不可為空。</param>
    /// <exception cref="std::invalid_argument">Thrown when action is empty. / 當 action 為空時擲出。</exception>
    static auto Post(core::LifetimeToken token, std::function<void()> action) -> void;

    /// <summary>
    /// Checks whether the caller is executing on the main UI thread.
    /// 檢查呼叫端是否運行於 UI 主執行緒。
    /// </summary>
    /// <returns>True if on the UI main thread; otherwise false. / 若處於 UI 主執行緒傳回 true，否則傳回 false。</returns>
    COMPAT_NODISCARD static auto CheckAccess() noexcept -> bool;

    /// <summary>
    /// Gets the global Dispatcher instance.
    /// 取得全域 Dispatcher 調度器實例。
    /// </summary>
    /// <returns>Reference to the global Dispatcher. / 全域 Dispatcher 引用。</returns>
    COMPAT_NODISCARD static auto GetDispatcher() noexcept -> Dispatcher&;

    /// <summary>
    /// Internally wakes up the UI message loop (thread-safe across threads).
    /// 內部喚醒 UI 訊息迴圈 (支援跨執行緒安全調用)。
    /// </summary>
    static auto WakeUpUIThread() -> void;

    // --- Application Environment Metadata / 應用程式環境中繼資訊 ---

    /// <summary>
    /// Gets the full path of the current executable.
    /// 取得當前執行檔完整路徑。
    /// </summary>
    /// <returns>Executable path string view. / 執行檔路徑字串視圖。</returns>
    COMPAT_NODISCARD static auto GetExecutablePath() -> compat::string_view;

    /// <summary>
    /// Gets the application startup directory path.
    /// 取得應用程式啟動目錄路徑。
    /// </summary>
    /// <returns>Startup directory string view. / 啟動目錄字串視圖。</returns>
    COMPAT_NODISCARD static auto GetStartupPath() -> compat::string_view;

    /// <summary>
    /// Gets the application product name.
    /// 取得應用程式產品名稱。
    /// </summary>
    /// <returns>Product name string view. / 產品名稱字串視圖。</returns>
    COMPAT_NODISCARD static auto GetProductName() -> compat::string_view;

    /// <summary>
    /// Sets the application product name.
    /// 設定應用程式產品名稱。
    /// </summary>
    /// <param name="name">Product name string view. / 產品名稱字串視圖。</param>
    static auto SetProductName(compat::string_view name) -> void;

    /// <summary>
    /// Gets the application company name.
    /// 取得應用程式發行公司名稱。
    /// </summary>
    /// <returns>Company name string view. / 公司名稱字串視圖。</returns>
    COMPAT_NODISCARD static auto GetCompanyName() -> compat::string_view;

    /// <summary>
    /// Sets the application company name.
    /// 設定應用程式發行公司名稱。
    /// </summary>
    /// <param name="name">Company name string view. / 公司名稱字串視圖。</param>
    static auto SetCompanyName(compat::string_view name) -> void;

    // --- Global Event Callbacks / 全域事件回呼 ---
    // Callback invoked on application exit / 應用程式結束回呼委派
    using ExitCallback = std::function<void()>;
    // Callback invoked when message loop is idle / 訊息迴圈閒置回呼委派
    using IdleCallback = std::function<void()>;

    /// <summary>
    /// Registers an application exit event callback.
    /// 註冊應用程式結束事件回呼。
    /// </summary>
    /// <param name="handler">Exit callback function. / 結束回呼函式。</param>
    static auto AddExitHandler(ExitCallback handler) -> void;

    /// <summary>
    /// Registers an application idle event callback.
    /// 註冊應用程式閒置事件回呼。
    /// </summary>
    /// <param name="handler">Idle callback function. / 閒置回呼函式。</param>
    static auto AddIdleHandler(IdleCallback handler) -> void;

    // --- Global IoC Container Integration / 依賴反轉 (IoC) 全域容器整合 ---

    /// <summary>
    /// Configures the global IoC service provider.
    /// 配置全域 IoC 服務提供者。
    /// </summary>
    /// <param name="provider">Service provider instance; must not be nullptr. / 服務提供者實例，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when provider is nullptr. / 當 provider 為 nullptr 時擲出。</exception>
    static auto SetServiceProvider(std::shared_ptr<ioc::IServiceProvider> provider) -> void;

    /// <summary>
    /// Gets the global IoC service provider.
    /// 取得全域 IoC 服務提供者。
    /// </summary>
    /// <returns>Service provider pointer, or nullptr if not configured. / 服務提供者指標，若尚未配置傳回 nullptr。</returns>
    COMPAT_NODISCARD static auto GetServices() noexcept -> std::shared_ptr<ioc::IServiceProvider>;

    /// <summary>
    /// Resolves an optional service from the global IoC container.
    /// 從全域 IoC 容器解析選擇性服務。
    /// </summary>
    /// <typeparam name="TService">Target service type. / 目標服務型別。</typeparam>
    /// <returns>Service shared pointer, or nullptr if unregistered or container unconfigured. / 服務實例智慧指標，若未註冊或未配置容器傳回 nullptr。</returns>
    template<typename TService>
    COMPAT_NODISCARD static auto GetService() -> std::shared_ptr<TService> {
        auto sp = GetServices();
        return sp ? sp->GetService<TService>() : nullptr;
    }

    /// <summary>
    /// Resolves a required service from the global IoC container, throwing immediately if unconfigured or missing.
    /// 從全域 IoC 容器解析必要服務，若容器未配置或服務不存在立即擲出例外。
    /// </summary>
    /// <typeparam name="TService">Target service type. / 目標服務型別。</typeparam>
    /// <returns>Service shared pointer. / 服務實例智慧指標。</returns>
    /// <exception cref="cppui::core::InvalidOperationException">Thrown when ServiceProvider is unconfigured or service is not found. / 當尚未配置 IoC ServiceProvider 或找不到服務時擲出。</exception>
    template<typename TService>
    COMPAT_NODISCARD static auto GetRequiredService() -> std::shared_ptr<TService> {
        auto sp = GetServices();
        if (!sp) {
            throw cppui::core::InvalidOperationException("Application::GetRequiredService: ServiceProvider is not configured.");
        }
        auto svc = sp->GetService<TService>();
        if (!svc) {
            throw cppui::core::InvalidOperationException("Application::GetRequiredService: Required service was not found in ServiceProvider.");
        }
        return svc;
    }

    // --- Internal Form Registration (called by Form lifecycle) / 表單註冊內部介面 (由 Form 生命週期調用) ---

    /// <summary>
    /// Registers an open form instance in the global list.
    /// 註冊開啟中表單實例至全域清單。
    /// </summary>
    /// <param name="form">Form shared pointer; must not be nullptr. / 表單實例智慧指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when form is nullptr. / 當 form 為 nullptr 時擲出。</exception>
    static auto RegisterForm(std::shared_ptr<Form> form) -> void;

    /// <summary>
    /// Unregisters a closed or disposed form from the global list.
    /// 從全域清單註銷已關閉或處置之表單。
    /// </summary>
    /// <param name="form">Raw pointer to the form; must not be nullptr. / 表單 raw 指標，不可為 nullptr。</param>
    /// <exception cref="std::invalid_argument">Thrown when form is nullptr. / 當 form 為 nullptr 時擲出。</exception>
    static auto UnregisterForm(Form* form) -> void;

    /// <summary>
    /// Sets the currently active form.
    /// 設定當前作用中表單。
    /// </summary>
    /// <param name="form">Form shared pointer. / 表單實例智慧指標。</param>
    static auto SetActiveForm(std::shared_ptr<Form> form) -> void;

    // --- Modern Host Builder Entry / 現代 Host 構建器入口 ---

    /// <summary>
    /// Creates an AppBuilder instance for fluent application configuration.
    /// 建立應用程式建構器 AppBuilder 實例。
    /// </summary>
    /// <returns>AppBuilder instance. / AppBuilder 構建器物件。</returns>
    static auto CreateBuilder() -> AppBuilder;
};

} // namespace app
} // namespace cppui
