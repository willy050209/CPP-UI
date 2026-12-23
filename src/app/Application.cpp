// filepath: src/app/Application.cpp
/**
 * @file Application.cpp
 * @brief Implements the Application static hub managing application lifecycle, event message loops, active forms, dispatching tasks, and fail-fast validation.
 *        實作 Application 靜態中樞，管理應用程式生命週期、事件訊息迴圈、作用中表單、任務派送與快速失敗參數驗證。
 */

#include "ui/app/Application.hpp"
#include "ui/app/AppBuilder.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#if defined(_WIN32) && (defined(__SANITIZE_ADDRESS__) || defined(_MSC_VER))
extern "C" __declspec(dllexport) const char* __asan_default_options() {
    return "windows_hook_legacy_allocators=false:detect_leaks=0:symbolize=0:abort_on_error=1";
}
#endif

namespace cppui {
namespace app {

namespace {

// Global application lifecycle state / 全域應用程式生命週期狀態
std::mutex s_formsMutex;
std::atomic<bool> s_isRunning{ false };
std::atomic<bool> s_exitRequested{ false };
ShutdownMode s_shutdownMode = ShutdownMode::OnMainWindowClose;
std::vector<std::shared_ptr<Form>> s_openForms;
std::weak_ptr<Form> s_activeForm;
std::shared_ptr<Form> s_mainForm;

// Application metadata / 應用程式中繼資訊
std::string s_productName = "CPPUI Application";
std::string s_companyName = "CPPUI";
std::string s_executablePath = "";
std::string s_startupPath = "";

// Callbacks, IoC provider, backend, and UI dispatcher / 事件回呼、IoC 提供者、平台後端與 UI 調度器
std::vector<Application::ExitCallback> s_exitHandlers;
std::vector<Application::IdleCallback> s_idleHandlers;
std::shared_ptr<ioc::IServiceProvider> s_serviceProvider;

PlatformBackend s_platformBackend = PlatformBackend::Win32;
Dispatcher s_dispatcher;

// Internal message pump loop shared by Run overloads / 由各 Run 多載共享的內部訊息泵迴圈
static auto RunInternal(std::shared_ptr<Form> mainForm) -> std::int32_t {
    {
        std::lock_guard<std::mutex> lock(s_formsMutex);
        s_mainForm = mainForm;
        s_isRunning = true;
        s_exitRequested = false;
    }
    s_dispatcher.SetMainThreadId(std::this_thread::get_id());

    if (mainForm) {
        mainForm->Show();
        Application::SetActiveForm(mainForm);
    }

    // Main message pump loop / 主訊息迴圈
    while (s_isRunning && !s_exitRequested) {
        // Drain cross-thread asynchronous tasks first / 先行處理並執行跨執行緒投遞的非同步任務
        s_dispatcher.DrainTasks();

        std::vector<std::shared_ptr<Form>> currentForms;
        std::shared_ptr<Form> currentMain;
        {
            std::lock_guard<std::mutex> lock(s_formsMutex);
            currentMain = s_mainForm;
            if (s_shutdownMode == ShutdownMode::OnMainWindowClose) {
                if (currentMain && currentMain->IsDisposed()) {
                    break;
                }
            } else if (s_shutdownMode == ShutdownMode::OnLastWindowClose) {
                if (s_openForms.empty()) {
                    break;
                }
            }
            // Poll events on a snapshot to tolerate mutations during callbacks / 使用表單清單快照輪詢事件，避免回呼期間修改清單
            currentForms = s_openForms;
        }

        for (auto& f : currentForms) {
            if (f && !f->IsDisposed()) {
                if (const auto win = f->GetPlatformWindow()) {
                    if (!win->IsClosed()) {
                        win->PollEvents();
                    }
                }
            }
        }

        s_dispatcher.DrainTasks();

        std::shared_ptr<pal::IPlatformWindow> waitWin;
        {
            std::lock_guard<std::mutex> lock(s_formsMutex);
            if (s_openForms.empty()) {
                break;
            }
            if (s_mainForm) {
                if (const auto win = s_mainForm->GetPlatformWindow()) {
                    if (!win->IsClosed()) {
                        waitWin = win;
                    }
                }
            }
            if (!waitWin) {
                for (auto& f : s_openForms) {
                    if (f && !f->IsDisposed()) {
                        if (const auto win = f->GetPlatformWindow()) {
                            if (!win->IsClosed()) {
                                waitWin = win;
                                break;
                            }
                        }
                    }
                }
            }
        }

        const auto idleHandlers = s_idleHandlers;
        for (const auto& idleHandler : idleHandlers) {
            idleHandler();
        }

        // Wait for next window event on main form or first available open form / 於主表單或任一開啟表單等待下次視窗事件
        if (waitWin) {
            waitWin->WaitEvents(16);
        } else {
            break;
        }
    }

    Application::Exit();
    return 0;
}

} // anonymous namespace

auto Application::Run() -> std::int32_t {
    return RunInternal(nullptr);
}

auto Application::Run(Form* mainForm) -> std::int32_t {
    if (!mainForm) {
        throw std::invalid_argument("Application::Run: mainForm cannot be null.");
    }
    const std::shared_ptr<Form> sharedForm(mainForm);
    return RunInternal(sharedForm);
}

auto Application::Run(std::shared_ptr<Form> mainForm) -> std::int32_t {
    if (!mainForm) {
        throw std::invalid_argument("Application::Run: mainForm cannot be null.");
    }
    return RunInternal(std::move(mainForm));
}

auto Application::Exit() -> void {
    std::vector<std::shared_ptr<Form>> formsCopy;
    {
        std::lock_guard<std::mutex> lock(s_formsMutex);
        if (s_exitRequested) {
            return;
        }
        s_exitRequested = true;
        s_isRunning = false;
        // Move open forms snapshot out and clear shared state under lock / 於持鎖下移出開啟表單快照並清空共用狀態
        formsCopy = std::move(s_openForms);
        s_openForms.clear();
        s_mainForm.reset();
        s_activeForm.reset();
    }

    // Close all open forms outside lock to prevent deadlock with UnregisterForm / 於解鎖後關閉表單避免與 UnregisterForm 死鎖
    for (auto& f : formsCopy) {
        if (f && !f->IsDisposed()) {
            f->Close();
        }
    }

    const auto exitHandlers = std::move(s_exitHandlers);
    s_exitHandlers.clear();
    for (const auto& handler : exitHandlers) {
        handler();
    }
    s_idleHandlers.clear();
    s_dispatcher.Clear();
}

auto Application::ExitThread() -> void {
    Exit();
}

auto Application::DoEvents() -> void {
    s_dispatcher.DrainTasks();
    std::vector<std::shared_ptr<Form>> currentForms;
    {
        std::lock_guard<std::mutex> lock(s_formsMutex);
        currentForms = s_openForms;
    }
    for (auto& f : currentForms) {
        if (f && !f->IsDisposed()) {
            if (const auto win = f->GetPlatformWindow()) {
                if (!win->IsClosed()) {
                    win->PollEvents();
                }
            }
        }
    }
    s_dispatcher.DrainTasks();
    const auto idleHandlers = s_idleHandlers;
    for (const auto& idleHandler : idleHandlers) {
        idleHandler();
    }
}

auto Application::IsRunning() noexcept -> bool {
    std::lock_guard<std::mutex> lock(s_formsMutex);
    return s_isRunning;
}

auto Application::GetActiveForm() noexcept -> std::shared_ptr<Form> {
    std::lock_guard<std::mutex> lock(s_formsMutex);
    return s_activeForm.lock();
}

auto Application::GetOpenForms() -> std::vector<std::shared_ptr<Form>> {
    std::lock_guard<std::mutex> lock(s_formsMutex);
    return s_openForms;
}

auto Application::GetShutdownMode() noexcept -> ShutdownMode {
    return s_shutdownMode;
}

auto Application::SetShutdownMode(const ShutdownMode mode) noexcept -> void {
    s_shutdownMode = mode;
}

auto Application::GetExecutablePath() -> compat::string_view {
#if defined(_WIN32)
    if (s_executablePath.empty()) {
        char buffer[MAX_PATH] = { 0 };
        if (GetModuleFileNameA(nullptr, buffer, MAX_PATH) > 0) {
            s_executablePath = buffer;
        }
    }
#endif
    return s_executablePath;
}

auto Application::GetStartupPath() -> compat::string_view {
    if (s_startupPath.empty()) {
        const auto exePath = GetExecutablePath();
        if (!exePath.empty()) {
            const std::string path(exePath.data(), exePath.size());
            const auto lastSlash = path.find_last_of("\\/");
            if (lastSlash != std::string::npos) {
                s_startupPath = path.substr(0, lastSlash);
            }
        }
    }
    return s_startupPath;
}

auto Application::GetProductName() -> compat::string_view {
    return s_productName;
}

auto Application::SetProductName(const compat::string_view name) -> void {
    s_productName = std::string(name.data(), name.size());
}

auto Application::GetCompanyName() -> compat::string_view {
    return s_companyName;
}

auto Application::SetCompanyName(const compat::string_view name) -> void {
    s_companyName = std::string(name.data(), name.size());
}

auto Application::AddExitHandler(ExitCallback handler) -> void {
    if (handler) {
        s_exitHandlers.push_back(std::move(handler));
    }
}

auto Application::AddIdleHandler(IdleCallback handler) -> void {
    if (handler) {
        s_idleHandlers.push_back(std::move(handler));
    }
}

auto Application::SetServiceProvider(std::shared_ptr<ioc::IServiceProvider> provider) -> void {
    if (!provider) {
        throw std::invalid_argument("Application::SetServiceProvider: provider cannot be null.");
    }
    s_serviceProvider = std::move(provider);
}

auto Application::GetServices() noexcept -> std::shared_ptr<ioc::IServiceProvider> {
    return s_serviceProvider;
}

auto Application::RegisterForm(std::shared_ptr<Form> form) -> void {
    if (!form) {
        throw std::invalid_argument("Application::RegisterForm: form cannot be null.");
    }
    std::lock_guard<std::mutex> lock(s_formsMutex);
    for (const auto& existing : s_openForms) {
        if (existing.get() == form.get()) {
            return;
        }
    }
    s_openForms.push_back(form);
    s_activeForm = std::move(form);
}

auto Application::UnregisterForm(Form* form) -> void {
    if (!form) {
        throw std::invalid_argument("Application::UnregisterForm: form cannot be null.");
    }
    std::lock_guard<std::mutex> lock(s_formsMutex);
    s_openForms.erase(
        std::remove_if(s_openForms.begin(), s_openForms.end(),
            [form](const std::shared_ptr<Form>& item) -> bool {
                return item.get() == form;
            }),
        s_openForms.end());

    if (const auto active = s_activeForm.lock()) {
        if (active.get() == form) {
            s_activeForm.reset();
            if (!s_openForms.empty()) {
                s_activeForm = s_openForms.back();
            }
        }
    }
}

auto Application::SetActiveForm(std::shared_ptr<Form> form) -> void {
    std::lock_guard<std::mutex> lock(s_formsMutex);
    s_activeForm = std::move(form);
}

auto Application::CreateBuilder() -> AppBuilder {
    return AppBuilder();
}

auto Application::GetPlatformBackend() noexcept -> PlatformBackend {
    return s_platformBackend;
}

auto Application::SetPlatformBackend(const PlatformBackend backend) noexcept -> void {
    s_platformBackend = backend;
}

auto Application::Post(std::function<void()> action) -> void {
    if (!action) {
        throw std::invalid_argument("Application::Post: action cannot be empty.");
    }
    s_dispatcher.Post(std::move(action));
}

auto Application::Post(const core::LifetimeToken token, std::function<void()> action) -> void {
    if (!action) {
        throw std::invalid_argument("Application::Post: action cannot be empty.");
    }
    s_dispatcher.Post(token, std::move(action));
}

auto Application::CheckAccess() noexcept -> bool {
    return s_dispatcher.CheckAccess();
}

auto Application::GetDispatcher() noexcept -> Dispatcher& {
    return s_dispatcher;
}

auto Application::WakeUpUIThread() -> void {
    std::shared_ptr<pal::IPlatformWindow> targetWin;
    {
        std::lock_guard<std::mutex> lock(s_formsMutex);
        for (auto& f : s_openForms) {
            if (f && !f->IsDisposed()) {
                if (const auto win = f->GetPlatformWindow()) {
                    if (!win->IsClosed()) {
                        targetWin = win;
                        break;
                    }
                }
            }
        }
        if (!targetWin && s_mainForm) {
            if (const auto win = s_mainForm->GetPlatformWindow()) {
                if (!win->IsClosed()) {
                    targetWin = win;
                }
            }
        }
    }
    if (targetWin) {
        targetWin->WakeUp();
    }
}

} // namespace app
} // namespace cppui
