// filepath: tests/timer_test.cpp
/**
 * @file timer_test.cpp
 * @brief Comprehensive unit and integration tests for the Timer component (aligned with System.Windows.Forms.Timer).
 *        Timer 計時器元件 (對標 System.Windows.Forms.Timer) 完整功能與契約驗證。
 */

#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "compat/Compat.hpp"
#include "ui/app/Timer.hpp"
#include "ui/app/Application.hpp"

#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        compat::println("[FAIL] Assertion failed: " #cond " at line ", __LINE__); \
        assert(cond); \
    } \
} while(0)

namespace {

/// <summary>
/// Verifies default constructor and initial state of Timer.
/// 驗證 Timer 預設建構子與初始狀態。
/// </summary>
static auto Test1_DefaultConstructorAndInitialState() -> void {
    compat::println("--- Running Test1_DefaultConstructorAndInitialState ---");
    const cppui::app::Timer timer;
    TEST_ASSERT(timer.GetInterval() == 100);
    TEST_ASSERT(!timer.IsEnabled());
    TEST_ASSERT(timer.GetTag() == nullptr);
    TEST_ASSERT(timer.GetTickHandlerCount() == 0);
    compat::println("[PASS] Test1 passed.");
}

/// <summary>
/// Verifies custom interval construction, SetInterval, and Tag properties.
/// 驗證自訂間隔建構、SetInterval 與 Tag 屬性存取。
/// </summary>
static auto Test2_CustomIntervalAndProperties() -> void {
    compat::println("--- Running Test2_CustomIntervalAndProperties ---");
    cppui::app::Timer timer(250);
    TEST_ASSERT(timer.GetInterval() == 250);
    TEST_ASSERT(!timer.IsEnabled());

    timer.SetInterval(500);
    TEST_ASSERT(timer.GetInterval() == 500);

    const std::uintptr_t dummyTag = 0xABCD;
    timer.SetTag(reinterpret_cast<void*>(dummyTag));
    TEST_ASSERT(timer.GetTag() == reinterpret_cast<void*>(dummyTag));

    timer.SetTag(nullptr);
    TEST_ASSERT(timer.GetTag() == nullptr);
    compat::println("[PASS] Test2 passed.");
}

/// <summary>
/// Verifies fail-fast invalid_argument validation for non-positive intervals and empty callbacks.
/// 驗證非正數間隔與空回呼函式的 Fail-Fast 參數檢查。
/// </summary>
static auto Test3_FailFastParameterValidation() -> void {
    compat::println("--- Running Test3_FailFastParameterValidation ---");
    // Verify invalid intervals (<= 0)
    // 驗證非法間隔時間 (<= 0)
    bool threwZeroConstructor = false;
    try {
        [[maybe_unused]] const cppui::app::Timer t(0);
    } catch (const std::invalid_argument&) {
        threwZeroConstructor = true;
    }
    TEST_ASSERT(threwZeroConstructor);

    bool threwNegativeConstructor = false;
    try {
        [[maybe_unused]] const cppui::app::Timer t(-50);
    } catch (const std::invalid_argument&) {
        threwNegativeConstructor = true;
    }
    TEST_ASSERT(threwNegativeConstructor);

    cppui::app::Timer timer(100);
    bool threwSetIntervalZero = false;
    try {
        timer.SetInterval(0);
    } catch (const std::invalid_argument&) {
        threwSetIntervalZero = true;
    }
    TEST_ASSERT(threwSetIntervalZero);

    bool threwSetIntervalNegative = false;
    try {
        timer.SetInterval(-10);
    } catch (const std::invalid_argument&) {
        threwSetIntervalNegative = true;
    }
    TEST_ASSERT(threwSetIntervalNegative);

    // Verify empty callback handlers
    // 驗證空回呼函式
    bool threwEmptyOnTick0 = false;
    try {
        timer.OnTick(cppui::app::Timer::TickHandler{});
    } catch (const std::invalid_argument&) {
        threwEmptyOnTick0 = true;
    }
    TEST_ASSERT(threwEmptyOnTick0);

    bool threwEmptyOnTick1 = false;
    try {
        timer.OnTick(cppui::app::Timer::TickWithSenderHandler{});
    } catch (const std::invalid_argument&) {
        threwEmptyOnTick1 = true;
    }
    TEST_ASSERT(threwEmptyOnTick1);

    bool threwEmptyAddHandler0 = false;
    try {
        timer.AddTickHandler(cppui::app::Timer::TickHandler{});
    } catch (const std::invalid_argument&) {
        threwEmptyAddHandler0 = true;
    }
    TEST_ASSERT(threwEmptyAddHandler0);

    bool threwEmptyAddHandler1 = false;
    try {
        timer.AddTickHandler(cppui::app::Timer::TickWithSenderHandler{});
    } catch (const std::invalid_argument&) {
        threwEmptyAddHandler1 = true;
    }
    TEST_ASSERT(threwEmptyAddHandler1);

    compat::println("[PASS] Test3 passed.");
}

/// <summary>
/// Verifies Start, Stop, SetEnabled, and Restart state transitions.
/// 驗證 Start、Stop、SetEnabled 與 Restart 狀態轉換。
/// </summary>
static auto Test4_StartStopRestartStateTransitions() -> void {
    compat::println("--- Running Test4_StartStopRestartStateTransitions ---");
    cppui::app::Timer timer;
    TEST_ASSERT(!timer.IsEnabled());

    timer.Start();
    TEST_ASSERT(timer.IsEnabled());

    timer.Stop();
    TEST_ASSERT(!timer.IsEnabled());

    timer.SetEnabled(true);
    TEST_ASSERT(timer.IsEnabled());

    timer.SetEnabled(false);
    TEST_ASSERT(!timer.IsEnabled());

    timer.Restart();
    TEST_ASSERT(timer.IsEnabled());

    timer.Stop();
    TEST_ASSERT(!timer.IsEnabled());
    compat::println("[PASS] Test4 passed.");
}

/// <summary>
/// Verifies programmatic PerformTick dispatch to parameterless and sender-aware handlers.
/// 驗證程式化呼叫 PerformTick 對無參數與含 sender 回呼的派發行為。
/// </summary>
static auto Test5_ProgrammaticPerformTick() -> void {
    compat::println("--- Running Test5_ProgrammaticPerformTick ---");
    cppui::app::Timer timer(100);
    std::int32_t count1 = 0;
    std::int32_t count2 = 0;
    cppui::app::Timer* senderReceived = nullptr;

    timer.OnTick([&count1]() -> void {
        count1++;
    });

    timer.OnTick([&count2, &senderReceived](cppui::app::Timer& sender) -> void {
        count2++;
        senderReceived = &sender;
    });

    TEST_ASSERT(timer.GetTickHandlerCount() == 2);
    TEST_ASSERT(count1 == 0 && count2 == 0);

    timer.PerformTick();
    TEST_ASSERT(count1 == 1);
    TEST_ASSERT(count2 == 1);
    TEST_ASSERT(senderReceived == &timer);

    timer.PerformTick();
    TEST_ASSERT(count1 == 2);
    TEST_ASSERT(count2 == 2);
    compat::println("[PASS] Test5 passed.");
}

/// <summary>
/// Verifies adding multiple tick handlers and clearing them.
/// 驗證多個 Tick 處理常式的註冊與全部清除。
/// </summary>
static auto Test6_MultipleHandlersAndClearing() -> void {
    compat::println("--- Running Test6_MultipleHandlersAndClearing ---");
    cppui::app::Timer timer;
    TEST_ASSERT(timer.GetTickHandlerCount() == 0);

    timer.AddTickHandler([]() -> void {});
    timer.AddTickHandler([]() -> void {});
    timer.AddTickHandler([](cppui::app::Timer&) -> void {});
    TEST_ASSERT(timer.GetTickHandlerCount() == 3);

    timer.ClearTickHandlers();
    TEST_ASSERT(timer.GetTickHandlerCount() == 0);
    compat::println("[PASS] Test6 passed.");
}

/// <summary>
/// Verifies Timer move construction and move assignment semantics.
/// 驗證 Timer 的移動建構與移動賦值語意。
/// </summary>
static auto Test7_MoveSemantics() -> void {
    compat::println("--- Running Test7_MoveSemantics ---");
    cppui::app::Timer t1(350);
    t1.Start();
    TEST_ASSERT(t1.GetInterval() == 350);
    TEST_ASSERT(t1.IsEnabled());

    cppui::app::Timer t2 = std::move(t1);
    TEST_ASSERT(t2.GetInterval() == 350);
    TEST_ASSERT(t2.IsEnabled());

    cppui::app::Timer t3;
    t3 = std::move(t2);
    TEST_ASSERT(t3.GetInterval() == 350);
    TEST_ASSERT(t3.IsEnabled());

    t3.Stop();
    TEST_ASSERT(!t3.IsEnabled());
    compat::println("[PASS] Test7 passed.");
}

/// <summary>
/// Verifies real-time interval scheduling and message pump dispatch via Application::DoEvents.
/// 驗證即時週期排程與透過 Application::DoEvents 的訊息幫浦派發。
/// </summary>
static auto Test8_RealTimeIntervalAndMessagePump() -> void {
    compat::println("--- Running Test8_RealTimeIntervalAndMessagePump ---");
    cppui::app::Timer timer(20);
    std::atomic<std::int32_t> tickCount{ 0 };

    timer.OnTick([&tickCount]() -> void {
        tickCount++;
    });

    timer.Start();

    // Wait for timer expiration and dispatch through DoEvents
    // 等待計時器到期並透過 DoEvents 派發
    for (std::int32_t i = 0; i < 20; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        cppui::app::Application::DoEvents();
        if (tickCount.load() >= 1) {
            break;
        }
    }

    const std::int32_t capturedTicks = tickCount.load();
    TEST_ASSERT(capturedTicks >= 1);

    // Confirm no more ticks fire after stopping the timer
    // 停止計時器後確認不會再觸發
    timer.Stop();
    for (std::int32_t i = 0; i < 5; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        cppui::app::Application::DoEvents();
    }

    TEST_ASSERT(tickCount.load() == capturedTicks);
    compat::println("[PASS] Test8 passed.");
}

/// <summary>
/// Verifies that Timer tick handlers execute on the UI thread with CheckAccess() == true.
/// 驗證 Timer Tick 回呼確實在 UI 執行緒上執行（CheckAccess() == true）。
/// </summary>
static auto Test9_UIThreadAffinity() -> void {
    compat::println("--- Running Test9_UIThreadAffinity ---");
    cppui::app::Timer timer(15);
    bool checkAccessResult = false;
    bool handlerRan = false;

    timer.OnTick([&checkAccessResult, &handlerRan]() -> void {
        handlerRan = true;
        checkAccessResult = cppui::app::Application::CheckAccess();
    });

    timer.Start();
    for (std::int32_t i = 0; i < 20; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        cppui::app::Application::DoEvents();
        if (handlerRan) {
            break;
        }
    }
    timer.Stop();

    TEST_ASSERT(handlerRan);
    TEST_ASSERT(checkAccessResult);
    compat::println("[PASS] Test9 passed.");
}

/// <summary>
/// Verifies cppui::controls::Timer alias and safe RAII destruction while scheduler is active.
/// 驗證 cppui::controls::Timer 命名空間別名與在排程啟用狀態下的 RAII 安全解構。
/// </summary>
static auto Test10_ControlsNamespaceAliasAndRAIIDestruction() -> void {
    compat::println("--- Running Test10_ControlsNamespaceAliasAndRAIIDestruction ---");
    // Verify cppui::controls::Timer namespace alias works as expected
    // 驗證 cppui::controls::Timer 命名空間別名正常運作
    {
        cppui::controls::Timer ctrlTimer(20);
        ctrlTimer.Start();
        TEST_ASSERT(ctrlTimer.IsEnabled());
        // Automatically destroyed on leaving scope / 離開區域作用域自動解構
    }

    // Wait briefly after destruction to verify background scheduler performs no invalid accesses
    // 解構後等待一段時間，確認背景排程器無任何違規存取或記憶體崩潰
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    cppui::app::Application::DoEvents();

    compat::println("[PASS] Test10 passed.");
}

/// <summary>
/// Verifies Pimpl deep constness on const Timer references.
/// 驗證 const Timer 參考上的 Pimpl 深層常數性。
/// </summary>
static auto Test11_PimplDeepConstness() -> void {
    compat::println("--- Running Test11_PimplDeepConstness ---");
    cppui::app::Timer timer(300);
    timer.Start();
    timer.SetTag(reinterpret_cast<void*>(0x1234));

    const cppui::app::Timer& constTimer = timer;
    TEST_ASSERT(constTimer.GetInterval() == 300);
    TEST_ASSERT(constTimer.IsEnabled());
    TEST_ASSERT(constTimer.GetTag() == reinterpret_cast<void*>(0x1234));
    TEST_ASSERT(constTimer.GetTickHandlerCount() == 0);

    timer.Stop();
    TEST_ASSERT(!constTimer.IsEnabled());
    compat::println("[PASS] Test11 passed.");
}

/// <summary>
/// Covers moved-from Timer guards, self-move, empty moves, active SetInterval,
/// idempotent SetEnabled, and LifetimeToken AddTickHandler branches.
/// 覆蓋 Timer 移動後防護、自我移動、空移動、啟動中 SetInterval、重複 SetEnabled 與 LifetimeToken 分支。
/// </summary>
static auto Test12_MovedFromAndEdgeBranches() -> void {
    compat::println("--- Running Test12_MovedFromAndEdgeBranches ---");
    // 1. Moved-from guards
    cppui::app::Timer t1(50);
    cppui::app::Timer t2(std::move(t1));
    TEST_ASSERT(t1.GetInterval() == 100);
    t1.SetInterval(200);
    TEST_ASSERT(!t1.IsEnabled());
    t1.SetEnabled(true);
    t1.PerformTick();
    TEST_ASSERT(t1.GetTag() == nullptr);
    t1.SetTag(&t2);
    t1.AddTickHandler([]() -> void {});
    t1.AddTickHandler([](cppui::app::Timer&) -> void {});
    t1.ClearTickHandlers();
    TEST_ASSERT(t1.GetTickHandlerCount() == 0U);

    // 2. Self-move & empty move-ctor / move-assign
    cppui::app::Timer* const pSelf = &t2;
    t2 = std::move(*pSelf);
    cppui::app::Timer tEmptyCtor(std::move(t1));
    t2 = std::move(tEmptyCtor);
    TEST_ASSERT(!t2.IsEnabled());

    // 3. Active SetInterval & idempotent SetEnabled
    cppui::app::Timer tRun(60);
    tRun.Start();
    tRun.SetEnabled(true);
    tRun.SetInterval(30);
    tRun.Stop();
    tRun.SetEnabled(false);

    // 4. LifetimeToken overload of AddTickHandler
    bool threwEmptyTokenHandler = false;
    try {
        tRun.AddTickHandler(cppui::core::LifetimeToken::Create(), cppui::app::Timer::TickHandler{});
    } catch (const std::invalid_argument&) {
        threwEmptyTokenHandler = true;
    }
    TEST_ASSERT(threwEmptyTokenHandler);

    auto tok = cppui::core::LifetimeToken::Create();
    std::int32_t tokenTicks = 0;
    tRun.AddTickHandler(tok, [&tokenTicks]() -> void {
        ++tokenTicks;
    });
    tRun.PerformTick();
    TEST_ASSERT(tokenTicks == 1);
    tok.Invalidate();
    tRun.PerformTick();
    TEST_ASSERT(tokenTicks == 1);

    compat::println("[PASS] Test12 passed.");
}

} // namespace

/// <summary>
/// Entry point executing all Timer unit and integration tests.
/// 測試進入點，執行所有 Timer 單元與整合測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("====================================================");
    compat::println("       CPPUI Timer Unit & Integration Test Suite    ");
    compat::println("====================================================");

    Test1_DefaultConstructorAndInitialState();
    Test2_CustomIntervalAndProperties();
    Test3_FailFastParameterValidation();
    Test4_StartStopRestartStateTransitions();
    Test5_ProgrammaticPerformTick();
    Test6_MultipleHandlersAndClearing();
    Test7_MoveSemantics();
    Test8_RealTimeIntervalAndMessagePump();
    Test9_UIThreadAffinity();
    Test10_ControlsNamespaceAliasAndRAIIDestruction();
    Test11_PimplDeepConstness();
    Test12_MovedFromAndEdgeBranches();

    compat::println("====================================================");
    compat::println("   ALL 11 TIMER UNIT TESTS PASSED SUCCESSFULLY!     ");
    compat::println("====================================================");
    return 0;
}
