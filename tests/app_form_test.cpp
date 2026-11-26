// filepath: tests/app_form_test.cpp
/**
 * @file app_form_test.cpp
 * @brief Unit tests for Application & Form lifecycle, event loop, backend switching, and fail-fast contract exceptions.
 *        Application & Form 生命週期、事件迴圈、後端切換與契約例外單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Form.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/core/Exceptions.hpp"
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

/// <summary>
/// Test Form subclass for verifying lifecycle callbacks and close cancellation.
/// 測試用 Form 衍生類別，用於驗證生命週期回呼與取消關閉。
/// </summary>
class LifecycleTestForm final : public cppui::app::Form {
public:
    LifecycleTestForm() {
        SetTitle("Lifecycle Test Form");
        SetFormSize(640, 480);
    }

    auto OnLoad() -> void override {
        cppui::app::Form::OnLoad();
        events.push_back("Load");
    }

    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        events.push_back("Shown");
    }

    auto OnFormClosing(cppui::app::FormClosingEventArgs& e) -> void override {
        cppui::app::Form::OnFormClosing(e);
        events.push_back("Closing");
        if (cancelClose) {
            e.Cancel = true;
        }
    }

    auto OnFormClosed(cppui::app::FormClosedEventArgs& e) -> void override {
        cppui::app::Form::OnFormClosed(e);
        events.push_back("Closed");
    }

    std::vector<std::string> events;
    bool cancelClose = false;
};

/// <summary>
/// Test Form subclass that automatically closes when shown.
/// 測試用 Form 衍生類別，於顯示後自動關閉視窗。
/// </summary>
class AutoCloseForm final : public cppui::app::Form {
public:
    AutoCloseForm() {
        SetTitle("Auto Close Form");
    }

    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
#if defined(_WIN32)
        if (GetPlatformWindow() && GetPlatformWindow()->GetNativeHandle()) {
            ::PostMessageW(static_cast<HWND>(GetPlatformWindow()->GetNativeHandle()), WM_CLOSE, 0, 0);
        } else {
            Close();
        }
#else
        Close();
#endif
    }
};

/// <summary>
/// Verifies default values and setters of Form properties.
/// 驗證 Form 基本屬性與預設值讀寫。
/// </summary>
static auto TestFormPropertiesAndDefaults() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Form 基本屬性與預設值...");
    const auto form = std::make_shared<app::Form>();

    assert(form->GetTitle() == "CPPUI Form");
    assert(form->GetFormSize().width == 800.0f);
    assert(form->GetFormSize().height == 600.0f);
    assert(form->GetStartPosition() == app::FormStartPosition::CenterScreen);
    assert(form->GetWindowState() == app::WindowState::Normal);
    assert(form->GetDialogResult() == app::DialogResult::None);

    form->SetTitle("New Title");
    assert(form->GetTitle() == "New Title");

    form->SetFormSize(1024, 768);
    assert(form->GetFormSize().width == 1024.0f);
    assert(form->GetFormSize().height == 768.0f);

    form->SetStartPosition(app::FormStartPosition::Manual);
    assert(form->GetStartPosition() == app::FormStartPosition::Manual);

    form->SetWindowState(app::WindowState::Maximized);
    assert(form->GetWindowState() == app::WindowState::Maximized);

    compat::println("  ✔ Form 屬性讀寫驗證通過！");
}

/// <summary>
/// Verifies Form lifecycle callbacks and close cancellation mechanism.
/// 驗證 Form 生命週期回呼與取消關閉機制。
/// </summary>
static auto TestFormLifecycle() -> void {
    compat::println("[Test] 測試 Form 生命週期回呼與取消關閉機制...");
    const auto form = std::make_shared<LifecycleTestForm>();

    form->Show();
    assert(form->events.size() == 2);
    assert(form->events[0] == "Load");
    assert(form->events[1] == "Shown");

    // Test close cancellation
    // 測試取消關閉
    form->cancelClose = true;
    form->Close();

    assert(form->events.size() == 3);
    assert(form->events[2] == "Closing");
    // Window should not be disposed when cancelled
    // 因被取消，視窗不應關閉
    assert(form->IsDisposed() == false);

    // Test normal close
    // 測試正常關閉
    form->cancelClose = false;
    form->Close();

    assert(form->events.size() == 5);
    assert(form->events[3] == "Closing");
    assert(form->events[4] == "Closed");
    assert(form->IsDisposed() == true);

    compat::println("  ✔ Form 生命週期與 FormClosing 取消機制驗證通過！");
}

/// <summary>
/// Verifies Form DialogResult property updates.
/// 驗證 Form 模態對話框與 DialogResult。
/// </summary>
static auto TestFormModalDialogResult() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Form 模態對話框與 DialogResult...");
    const auto form = std::make_shared<app::Form>();

    // Simulate setting DialogResult in modal flow
    // 模擬在模態中設定 DialogResult 並關閉
    form->SetDialogResult(app::DialogResult::OK);
    assert(form->GetDialogResult() == app::DialogResult::OK);

    compat::println("  ✔ Form DialogResult 驗證通過！");
}

/// <summary>
/// Verifies global Application management, open forms tracking, and DoEvents.
/// 驗證 Application 全域中樞與表單登記。
/// </summary>
static auto TestApplicationManagement() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Application 全域中樞與表單登記...");

    assert(app::Application::GetShutdownMode() == app::ShutdownMode::OnMainWindowClose);
    app::Application::SetShutdownMode(app::ShutdownMode::OnLastWindowClose);
    assert(app::Application::GetShutdownMode() == app::ShutdownMode::OnLastWindowClose);

    app::Application::SetProductName("CPPUI App");
    app::Application::SetCompanyName("Antigravity Inc.");
    assert(app::Application::GetProductName() == "CPPUI App");
    assert(app::Application::GetCompanyName() == "Antigravity Inc.");

    const auto form1 = std::make_shared<app::Form>();
    form1->SetTitle("Form 1");
    const auto form2 = std::make_shared<app::Form>();
    form2->SetTitle("Form 2");

    form1->Show();
    form2->Show();

    auto openForms = app::Application::GetOpenForms();
    assert(openForms.size() == 2);

    form1->Close();
    openForms = app::Application::GetOpenForms();
    assert(openForms.size() == 1);

    form2->Close();
    openForms = app::Application::GetOpenForms();
    assert(openForms.empty());

    // Verify DoEvents processes queue without crashing
    // 測試 DoEvents 不崩潰且可正常處理佇列
    app::Application::DoEvents();

    compat::println("  ✔ Application 全域表單登記與中樞管理驗證通過！");
}

/// <summary>
/// Verifies AppBuilder and Generic Host service registration and resolution.
/// 驗證 AppBuilder 與 Generic Host 啟動流與服務解析。
/// </summary>
static auto TestAppBuilderGenericHost() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 AppBuilder 與 Generic Host 啟動流...");
    auto builder = app::Application::CreateBuilder();

    builder.Services().AddTransient<LifecycleTestForm>();
    auto host = builder.Build();

    assert(host.Services() != nullptr);
    const auto form = host.Services()->GetService<LifecycleTestForm>();
    assert(form != nullptr);
    assert(form->GetTitle() == "Lifecycle Test Form");

    compat::println("  ✔ AppBuilder 與 Host 服務解析驗證通過！");
}

/// <summary>
/// Verifies global Application Exit and Idle event handlers.
/// 驗證 Application 全域 Exit 與 Idle 監聽回呼調度。
/// </summary>
static auto TestApplicationExitAndIdleHandlers() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Application 全域 Exit 與 Idle 監聽回呼...");
    static bool s_idleTriggered = false;
    static bool s_exitTriggered = false;
    s_idleTriggered = false;
    s_exitTriggered = false;

    app::Application::AddIdleHandler([]() -> void {
        s_idleTriggered = true;
    });

    app::Application::AddExitHandler([]() -> void {
        s_exitTriggered = true;
    });

    app::Application::DoEvents();
    assert(s_idleTriggered == true);

    app::Application::Exit();
    assert(s_exitTriggered == true);

    compat::println("  ✔ Application 全域 Exit / Idle 回呼調度驗證通過！");
}

/// <summary>
/// Verifies external Form closing and closed event delegates.
/// 驗證 Form 外部委派監聽與取消關閉機制。
/// </summary>
static auto TestFormDelegatesAndCancel() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Form 外部委派監聽 (AddClosingHandler / AddClosedHandler)...");
    const auto form = std::make_shared<app::Form>();
    form->SetTitle("Delegate Form");

    bool cancelRequested = true;
    bool closingInvoked = false;
    bool closedInvoked = false;

    form->AddClosingHandler([&](app::Form&, app::FormClosingEventArgs& e) -> void {
        closingInvoked = true;
        if (cancelRequested) {
            e.Cancel = true;
        }
    });

    form->AddClosedHandler([&](app::Form&, app::FormClosedEventArgs&) -> void {
        closedInvoked = true;
    });

    form->Show();
    assert(form->IsDisposed() == false);

    // First Close: delegate intercepts and cancels closure
    // 第一次 Close，委派攔截並取消關閉
    form->Close();
    assert(closingInvoked == true);
    assert(closedInvoked == false);
    assert(form->IsDisposed() == false);

    // Second Close: closure permitted
    // 第二次 Close，允許關閉
    cancelRequested = false;
    form->Close();
    assert(closedInvoked == true);
    assert(form->IsDisposed() == true);

    compat::println("  ✔ Form 外部委派監聽與取消關閉機制驗證通過！");
}

/// <summary>
/// Verifies native WM_CLOSE / WindowClose event dispatch and cancellation.
/// 驗證原生 WM_CLOSE / WindowClose 事件分發與取消機制。
/// </summary>
static auto TestWindowClosePlatformEventHandling() -> void {
    compat::println("[Test] 測試原生 WM_CLOSE / WindowClose 事件分發與取消機制...");
    const auto form = std::make_shared<LifecycleTestForm>();
    form->Show();
    assert(form->IsDisposed() == false);

    // 1. Simulate native close message while Form cancels closure
    // 1. 模擬原生發送關閉訊息，但表單設定取消
    form->cancelClose = true;
#if defined(_WIN32)
    if (form->GetPlatformWindow() && form->GetPlatformWindow()->GetNativeHandle()) {
        ::PostMessageW(static_cast<HWND>(form->GetPlatformWindow()->GetNativeHandle()), WM_CLOSE, 0, 0);
        form->GetPlatformWindow()->PollEvents();
    } else {
        form->Close();
    }
#else
    form->Close();
#endif
    // Cancellation succeeded; window must remain open
    // 取消成功，不應被關閉
    assert(form->IsDisposed() == false);

    // 2. Simulate native close message while Form allows closure
    // 2. 模擬原生發送關閉訊息，表單允許關閉
    form->cancelClose = false;
#if defined(_WIN32)
    if (form->GetPlatformWindow() && form->GetPlatformWindow()->GetNativeHandle()) {
        ::PostMessageW(static_cast<HWND>(form->GetPlatformWindow()->GetNativeHandle()), WM_CLOSE, 0, 0);
        form->GetPlatformWindow()->PollEvents();
    } else {
        form->Close();
    }
#else
    form->Close();
#endif
    // Disposed successfully
    // 成功銷毀
    assert(form->IsDisposed() == true);
    compat::println("  ✔ 原生關閉事件分發與取消機制驗證通過！");
}

/// <summary>
/// Verifies Application::Run cleanly exits message loop when main window closes.
/// 驗證 Application::Run 於主視窗關閉時乾淨退出訊息迴圈。
/// </summary>
static auto TestApplicationRunCleanExit() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Application::Run 於主視窗關閉時乾淨退出訊息迴圈...");
    app::Application::SetShutdownMode(app::ShutdownMode::OnMainWindowClose);
    const auto form = std::make_shared<AutoCloseForm>();
    [[maybe_unused]] const std::int32_t exitCode = app::Application::Run(form);
    assert(exitCode == 0);
    assert(app::Application::IsRunning() == false);
    assert(form->IsDisposed() == true);
    compat::println("  ✔ Application::Run 主視窗關閉退出迴圈驗證通過！");
}

/// <summary>
/// Verifies PlatformBackend selection and AppBuilder fluent backend configuration.
/// 驗證 PlatformBackend 選擇與 AppBuilder 鏈式配置。
/// </summary>
static auto TestPlatformBackendSelection() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 PlatformBackend 選擇與 AppBuilder 鏈式配置...");

    // Default backend is Win32
    // 預設為 Win32
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Win32);

    app::Application::SetPlatformBackend(app::PlatformBackend::Skia);
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);

    app::Application::SetPlatformBackend(app::PlatformBackend::Win32);
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Win32);

    // Test AppBuilder fluent configuration
    // 測試 AppBuilder 鏈式設定
    auto builder1 = app::Application::CreateBuilder();
    builder1.UseSkia();
    [[maybe_unused]] auto host1 = builder1.Build();
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);

    auto builder2 = app::Application::CreateBuilder();
    builder2.UseWin32();
    [[maybe_unused]] auto host2 = builder2.Build();
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Win32);

    auto builder3 = app::Application::CreateBuilder();
    builder3.UsePlatformBackend(app::PlatformBackend::Skia);
    [[maybe_unused]] auto host3 = builder3.Build();
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);

    // Restore default Win32 backend
    // 重設回 Win32
    app::Application::SetPlatformBackend(app::PlatformBackend::Win32);
    compat::println("  ✔ PlatformBackend 選擇與 AppBuilder 配置驗證通過！");
}

/// <summary>
/// Verifies cross-thread task posting via Dispatcher and execution on UI thread.
/// 驗證 Dispatcher 跨執行緒任務投遞與 UI 執行緒執行。
/// </summary>
static auto TestDispatcherCrossThreadExecution() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Dispatcher 跨執行緒任務投遞與 UI 執行緒執行...");

    assert(app::Application::CheckAccess() == true);

    std::atomic<bool> workerCheckedAccess{false};
    std::atomic<bool> taskExecuted{false};
    std::thread::id taskExecutedThreadId;

    std::thread worker([&]() -> void {
        // Background thread CheckAccess should return false
        // 背景執行緒呼叫 CheckAccess 應回傳 false
        workerCheckedAccess = app::Application::CheckAccess();

        // Post task from background thread to main thread
        // 背景執行緒向主執行緒派發任務
        app::Application::Post([&]() -> void {
            taskExecuted = true;
            taskExecutedThreadId = std::this_thread::get_id();
        });
    });

    worker.join();

    assert(workerCheckedAccess == false);
    // Task has not been drained on main thread yet
    // 尚未在主執行緒 DrainTasks
    assert(taskExecuted == false);

    // Process async tasks on main thread via DoEvents
    // 在主執行緒呼叫 DoEvents 處理非同步任務
    app::Application::DoEvents();

    assert(taskExecuted == true);
    assert(taskExecutedThreadId == std::this_thread::get_id());

    compat::println("  ✔ Dispatcher 跨執行緒非同步任務調度與主執行緒執行驗證通過！");
}

/// <summary>
/// Verifies Fail-Fast contract guards and exceptions on null/invalid arguments.
/// 驗證 Application & AppHost 契約防禦與例外檢查 (Fail-Fast Checks)。
/// </summary>
static auto TestFailFastContracts() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 Application 契約防禦與例外驗證 (Fail-Fast Checks)...");

    // 1. Application::Run((Form*)nullptr) must throw std::invalid_argument
    // 1. Application::Run((Form*)nullptr) 應擲出 std::invalid_argument
    bool caughtRawNullRun = false;
    try {
        app::Form* const nullForm = nullptr;
        app::Application::Run(nullForm);
    } catch (const std::invalid_argument&) {
        caughtRawNullRun = true;
    }
    assert(caughtRawNullRun);

    // 2. Application::Run(shared_ptr<Form>(nullptr)) must throw std::invalid_argument
    // 2. Application::Run(shared_ptr<Form>(nullptr)) 應擲出 std::invalid_argument
    bool caughtSharedNullRun = false;
    try {
        const std::shared_ptr<app::Form> nullSharedForm;
        app::Application::Run(nullSharedForm);
    } catch (const std::invalid_argument&) {
        caughtSharedNullRun = true;
    }
    assert(caughtSharedNullRun);

    // 3. Application::Post(nullptr) must throw std::invalid_argument
    // 3. Application::Post(nullptr) 應擲出 std::invalid_argument
    bool caughtNullPost = false;
    try {
        const std::function<void()> emptyAction;
        app::Application::Post(emptyAction);
    } catch (const std::invalid_argument&) {
        caughtNullPost = true;
    }
    assert(caughtNullPost);

    // 4. Application::SetServiceProvider(nullptr) must throw std::invalid_argument
    // 4. Application::SetServiceProvider(nullptr) 應擲出 std::invalid_argument
    bool caughtNullProvider = false;
    try {
        app::Application::SetServiceProvider(nullptr);
    } catch (const std::invalid_argument&) {
        caughtNullProvider = true;
    }
    assert(caughtNullProvider);

    // 5. Application::RegisterForm(nullptr) must throw std::invalid_argument
    // 5. Application::RegisterForm(nullptr) 應擲出 std::invalid_argument
    bool caughtNullRegister = false;
    try {
        app::Application::RegisterForm(nullptr);
    } catch (const std::invalid_argument&) {
        caughtNullRegister = true;
    }
    assert(caughtNullRegister);

    // 6. Application::UnregisterForm(nullptr) must throw std::invalid_argument
    // 6. Application::UnregisterForm(nullptr) 應擲出 std::invalid_argument
    bool caughtNullUnregister = false;
    try {
        app::Application::UnregisterForm(nullptr);
    } catch (const std::invalid_argument&) {
        caughtNullUnregister = true;
    }
    assert(caughtNullUnregister);

    // 7. Application::GetRequiredService<T>() without provider must throw InvalidOperationException
    // 7. Application::GetRequiredService<T>() 當無服務提供者時應擲出 InvalidOperationException
    bool caughtInvalidOpService = false;
    try {
        [[maybe_unused]] const auto unused = app::Application::GetRequiredService<LifecycleTestForm>();
    } catch (const cppui::core::InvalidOperationException&) {
        caughtInvalidOpService = true;
    }
    assert(caughtInvalidOpService);

    // 8. AppHost Run(nullptr) must throw std::invalid_argument
    // 8. AppHost Run(nullptr) 應擲出 std::invalid_argument
    bool caughtHostNullRun = false;
    try {
        auto host = app::Application::CreateBuilder().Build();
        const std::shared_ptr<app::Form> nullForm;
        host.Run(nullForm);
    } catch (const std::invalid_argument&) {
        caughtHostNullRun = true;
    }
    assert(caughtHostNullRun);

    compat::println("  ✔ Application & AppHost 契約防禦與例外驗證通過！");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==================================================");
    compat::println(" CPPUI Application & Form TDD Unit Test Suite");
    compat::println("==================================================");

    TestFormPropertiesAndDefaults();
    TestFormLifecycle();
    TestFormModalDialogResult();
    TestApplicationManagement();
    TestAppBuilderGenericHost();
    TestApplicationExitAndIdleHandlers();
    TestFormDelegatesAndCancel();
    TestWindowClosePlatformEventHandling();
    TestApplicationRunCleanExit();
    TestPlatformBackendSelection();
    TestDispatcherCrossThreadExecution();
    TestFailFastContracts();

    compat::println("==================================================");
    compat::println(" 全部 12 項 Application & Form 單元測試通過！");
    compat::println("==================================================");
    return 0;
}
