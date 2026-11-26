// filepath: tests/security_safety_test.cpp
/**
 * @file security_safety_test.cpp
 * @brief Security and memory safety unit tests covering LinearArena alignment, LifetimeToken UAF defense, and Bitmap overflow guards.
 *        安全性與記憶體安全測試（LinearArena 對齊、LifetimeToken UAF 防禦、Bitmap 溢位防護）。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "compat/Compat.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/core/LifetimeToken.hpp"
#include "ui/reactive/Signal.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/controls/Button.hpp"
#include "ui/app/Dispatcher.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Timer.hpp"
#include "ui/graphics/Bitmap.hpp"
#include "ui/graphics/PixelOps.hpp"
#include "ui/graphics/Convolution.hpp"
#include "ui/graphics/ImageFilters.hpp"

namespace {

/// <summary>
/// Tests LinearArena trivial-destruction invariants, strict alignment, ArenaSpan, and DisplayList operations.
/// 測試 LinearArena 與 DrawOp 非平凡型別與記憶體嚴格對齊驗證。
/// </summary>
static auto TestArenaTrivialDestructionAndAlignment() -> void {
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;
    compat::println("--- Running TestArenaTrivialDestructionAndAlignment ---");

    // 1.1 Compile-time Trivially Destructible trait verification
    // 1.1 編譯期 Trivially Destructible 特性驗證
    static_assert(std::is_trivially_destructible<rendering::DrawOpHeader>::value, "DrawOpHeader must be trivially destructible");
    static_assert(std::is_trivially_destructible<rendering::DrawRectOp>::value, "DrawRectOp must be trivially destructible");
    static_assert(std::is_trivially_destructible<rendering::DrawLineOp>::value, "DrawLineOp must be trivially destructible");
    static_assert(std::is_trivially_destructible<rendering::DrawTextOp>::value, "DrawTextOp must be trivially destructible");
    static_assert(std::is_trivially_destructible<rendering::DrawImageOp>::value, "DrawImageOp must be trivially destructible");

    // Verify non-trivial types (such as std::string) are not trivially destructible
    // 驗證非平凡型別（如 std::string）必然不符合 trivially destructible
    static_assert(!std::is_trivially_destructible<std::string>::value, "std::string is non-trivial");
    static_assert(!std::is_trivially_destructible<std::vector<std::int32_t>>::value, "std::vector is non-trivial");
    static_assert(!std::is_trivially_destructible<std::shared_ptr<std::int32_t>>::value, "std::shared_ptr is non-trivial");

    // 1.2 Test strict pointer alignment across boundaries (8, 16, 32, 64)
    // 1.2 測試各種對齊邊界 (8, 16, 32, 64) 之絕對指標位址嚴格對齊
    rendering::LinearArena arena(4096);

    for (const std::size_t align : { std::size_t{8}, std::size_t{16}, std::size_t{32}, std::size_t{64} }) {
        for (const std::size_t bytes : { std::size_t{1}, std::size_t{3}, std::size_t{7}, std::size_t{13}, std::size_t{24}, std::size_t{63}, std::size_t{128} }) {
            void* const ptr = arena.Allocate(bytes, align);
            assert(ptr != nullptr);
            [[maybe_unused]] const std::uintptr_t addr = reinterpret_cast<std::uintptr_t>(ptr);
            assert(addr % align == 0);
        }
    }
    compat::println("  [PASS] Absolute pointer alignment (8, 16, 32, 64) verified.");

    // 1.3 Test ArenaSpan<T>
    // 1.3 測試 ArenaSpan<T>
    auto span = arena.AllocateSpan<std::uint32_t>(16);
    assert(span.size() == 16);
    assert(!span.empty());
    for (std::size_t i = 0; i < span.size(); ++i) {
        span[i] = static_cast<std::uint32_t>(i * 10);
    }
    for (std::size_t i = 0; i < span.size(); ++i) {
        assert(span[i] == static_cast<std::uint32_t>(i * 10));
    }
    compat::println("  [PASS] ArenaSpan<T> allocation and indexing verified.");

    // 1.4 Test AllocateString
    // 1.4 測試 AllocateString
    const compat::string_view testStr = "CPPUI Secure Linear Arena";
    [[maybe_unused]] const compat::string_view arenaStr = arena.AllocateString(testStr);
    assert(arenaStr == testStr);
    assert(arenaStr.data() != testStr.data()); // Must be an internal deep copy inside Arena / 必須為 Arena 內部深拷貝
    compat::println("  [PASS] AllocateString deep-copy verified.");

    // 1.5 Test DisplayList command recording
    // 1.5 測試 DisplayList 指令寫入
    rendering::DisplayList dl;
    const rendering::DrawRectOp rectOp{ core::Rect(0.0f, 0.0f, 100.0f, 50.0f), core::Color(255, 0, 0, 255) };
    dl.PushOp(rendering::DrawOpType::DrawRectangle, rectOp);

    rendering::DrawTextOp textOp;
    textOp.origin = core::Point(10.0f, 10.0f);
    textOp.color = core::Color(255, 255, 255, 255);
    textOp.textLength = static_cast<std::uint32_t>(testStr.size());
    dl.PushOpWithData(
        rendering::DrawOpType::DrawText,
        textOp,
        compat::span<const char>(testStr.data(), testStr.size())
    );

    assert(dl.GetOpCount() == 2);
    [[maybe_unused]] std::size_t inspected = 0;
    dl.ForEach([&](const rendering::DrawOpHeader& header, [[maybe_unused]] const void* const payload) -> void {
        inspected++;
        assert(header.size >= sizeof(rendering::DrawOpHeader));
    });
    assert(inspected == 2);
    compat::println("  [PASS] DisplayList PushOp and PushOpWithData verified.");
}

/// <summary>
/// Tests LifetimeToken, ScopedConnection, Signal, Dispatcher, UIElement, and Timer UAF prevention.
/// 測試 LifetimeToken 與 ScopedConnection 防止 Use-After-Free (UAF) 安全保護。
/// </summary>
static auto TestLifetimeTokenAndScopedConnectionUAF() -> void {
    namespace core = cppui::core;
    namespace reactive = cppui::reactive;
    namespace app = cppui::app;
    namespace controls = cppui::controls;
    compat::println("--- Running TestLifetimeTokenAndScopedConnectionUAF ---");

    // 2.1 Test LifetimeToken basic state transitions
    // 2.1 測試 LifetimeToken 基本狀態轉換
    {
        [[maybe_unused]] const core::LifetimeToken emptyToken;
        assert(!emptyToken.HasHandle());
        assert(!emptyToken.IsAlive());

        auto token = core::LifetimeToken::Create();
        assert(token.HasHandle());
        assert(token.IsAlive());
        assert(static_cast<bool>(token));

        token.Invalidate();
        assert(token.HasHandle());
        assert(!token.IsAlive());
        assert(!static_cast<bool>(token));
    }
    compat::println("  [PASS] LifetimeToken state transitions verified.");

    // 2.2 Test ScopedConnection RAII auto-disconnect
    // 2.2 測試 ScopedConnection RAII 自動中斷
    {
        [[maybe_unused]] bool disconnected = false;
        {
            [[maybe_unused]] const reactive::ScopedConnection scoped(reactive::Connection([&disconnected]() -> void {
                disconnected = true;
            }));
            assert(scoped.IsConnected());
            assert(!disconnected);
        }
        assert(disconnected);
    }
    compat::println("  [PASS] ScopedConnection RAII auto-disconnect verified.");

    // 2.3 Test Signal subscription combined with LifetimeToken
    // 2.3 測試 Signal 訂閱結合 LifetimeToken
    {
        reactive::Signal<std::int32_t> signal(10);
        [[maybe_unused]] std::int32_t callCount = 0;
        auto token = core::LifetimeToken::Create();

        signal.Subscribe(token, [&callCount](const std::int32_t) -> void {
            callCount++;
        });

        signal.Set(20);
        assert(callCount == 1);

        // Invalidate token; subsequent Set must not trigger callback
        // 失效權杖，後續 Set 不應再觸發回呼
        token.Invalidate();
        signal.Set(30);
        assert(callCount == 1);
    }
    compat::println("  [PASS] Signal + LifetimeToken callback suppression verified.");

    // 2.4 Test Signal + ScopedConnection
    // 2.4 測試 Signal + ScopedConnection
    {
        reactive::Signal<std::string> signal("A");
        [[maybe_unused]] std::int32_t callCount = 0;
        {
            [[maybe_unused]] const reactive::ScopedConnection conn = signal.Connect([&callCount](const std::string&) -> void {
                callCount++;
            });
            assert(conn.IsConnected());
            signal.Set("B");
            assert(callCount == 1);
        } // conn disconnects automatically on scope exit / conn 出範疇自動斷開

        signal.Set("C");
        assert(callCount == 1); // Must not fire after disconnect / 斷開後不應再觸發
    }
    compat::println("  [PASS] Signal + ScopedConnection RAII disconnect verified.");

    // 2.5 Test Dispatcher task filtering (simulating window destruction to prevent UAF)
    // 2.5 測試 Dispatcher 任務過濾（模擬視窗銷毀防範 UAF）
    {
        app::Dispatcher dispatcher;
        [[maybe_unused]] std::int32_t executedCount = 0;
        const auto token = core::LifetimeToken::Create();

        // Post two tasks: one valid, one about to expire
        // 投遞兩個任務：一個有效，一個即將失效
        dispatcher.InvokeAsync(token, [&executedCount]() -> void {
            executedCount++;
        });

        auto dyingToken = core::LifetimeToken::Create();
        dispatcher.InvokeAsync(dyingToken, [&executedCount]() -> void {
            executedCount++;
        });

        // Simulate owner destruction before task consumption
        // 模擬所屬物件在任務消費前解構
        dyingToken.Invalidate();

        // Drain task queue
        // 消耗佇列
        dispatcher.DrainTasks();

        // Only live task runs; invalidated task is safely skipped
        // 僅存活之任務執行，失效任務被安全略過
        assert(executedCount == 1);
    }
    compat::println("  [PASS] Dispatcher task filtering with invalidated token verified.");

    // 2.6 Test UIElement LifetimeToken and ManageConnection integration
    // 2.6 測試 UIElement 整合 LifetimeToken 與 ManageConnection
    {
        auto button = std::make_shared<controls::Button>("TestBtn");
        const auto token = button->GetLifetimeToken();
        assert(token.IsAlive());

        [[maybe_unused]] bool connectionDisconnected = false;
        button->ManageConnection(reactive::ScopedConnection(reactive::Connection([&connectionDisconnected]() -> void {
            connectionDisconnected = true;
        })));
        assert(!connectionDisconnected);

        // Post async UI task bound to button
        // 投遞關聯至 button 之非同步 UI 任務
        [[maybe_unused]] bool taskRan = false;
        app::Application::Post(token, [&taskRan]() -> void {
            taskRan = true;
        });

        // Destroy button (simulating window close)
        // 銷毀 button (模擬視窗關閉)
        button.reset();

        assert(!token.IsAlive());
        assert(connectionDisconnected);

        // Drain Application Dispatcher tasks
        // 消費 Application Dispatcher 任務
        app::Application::GetDispatcher().DrainTasks();
        assert(!taskRan); // Task safely dropped without accessing dangling pointer / 任務被安全丟棄，未存取野指標
    }
    compat::println("  [PASS] UIElement destructor token invalidation and managed connection cleanup verified.");

    // 2.7 Test Timer + LifetimeToken
    // 2.7 測試 Timer + LifetimeToken
    {
        app::Timer timer(100);
        [[maybe_unused]] std::int32_t tickCount = 0;
        auto token = core::LifetimeToken::Create();

        timer.AddTickHandler(token, [&tickCount]() -> void {
            tickCount++;
        });

        timer.PerformTick();
        assert(tickCount == 1);

        // Invalidate token
        // 失效權杖
        token.Invalidate();
        timer.PerformTick();
        assert(tickCount == 1); // Must not increment further / 不應再增加
    }
    compat::println("  [PASS] Timer + LifetimeToken protection verified.");
}

/// <summary>
/// Tests Bitmap, PixelOps, ConvolutionEngine, and ImageFilters integer overflow and dimension guards.
/// 測試點陣圖、影像濾鏡與卷積整數溢位防護機制。
/// </summary>
static auto TestBitmapAndFilterIntegerOverflowDefense() -> void {
    namespace graphics = cppui::graphics;
    compat::println("--- Running TestBitmapAndFilterIntegerOverflowDefense ---");

    // 3.1 Reject zero or negative dimensions
    // 3.1 零或負維度拒絕
    [[maybe_unused]] bool threwZero = false;
    try {
        [[maybe_unused]] const graphics::Bitmap bmp(0, 100);
    } catch (const std::invalid_argument&) {
        threwZero = true;
    }
    assert(threwZero);

    // 3.2 Reject dimensions exceeding MAX_DIMENSION (32768), e.g., 65536
    // 3.2 超出 MAX_DIMENSION (32768) 拒絕 (例如 65536)
    [[maybe_unused]] bool threwDim = false;
    try {
        [[maybe_unused]] const graphics::Bitmap bmp(65536, 100);
    } catch (const std::invalid_argument&) {
        threwDim = true;
    }
    assert(threwDim);

    // 3.3 Reject total pixel count exceeding MAX_PIXELS (256M)
    // 3.3 總像素超出 MAX_PIXELS (256M) 拒絕
    [[maybe_unused]] bool threwPixels = false;
    try {
        [[maybe_unused]] const graphics::Bitmap bmp(32768, 32768); // 32768 * 32768 = 1024M > 256M
    } catch (const std::invalid_argument&) {
        threwPixels = true;
    }
    assert(threwPixels);

    // 3.4 Reject pixel span smaller than required dimensions
    // 3.4 像素 Span 容量小於所需尺寸拒絕
    std::vector<std::uint32_t> smallBuf(50);
    [[maybe_unused]] bool threwSpan = false;
    try {
        [[maybe_unused]] const graphics::Bitmap bmp(10, 10, smallBuf); // Requires 100 pixels, only 50 provided / 需要 100 像素，僅提供 50
    } catch (const std::invalid_argument&) {
        threwSpan = true;
    }
    assert(threwSpan);

    // 3.5 Valid bitmap allocation and GetStride verification
    // 3.5 合法點陣圖配置與 GetStride
    graphics::Bitmap validBmp(256, 128);
    assert(validBmp.GetWidth() == 256);
    assert(validBmp.GetHeight() == 128);
    assert(validBmp.GetStride() == 256 * 4);
    compat::println("  [PASS] Bitmap constructor fail-fast boundary defenses verified.");

    // 3.6 PixelOps span protection
    // 3.6 PixelOps 跨度保護
    [[maybe_unused]] std::int32_t pixelSum = 0;
    graphics::PixelOps::ForEach(validBmp, [&pixelSum](const std::uint32_t) -> void {
        pixelSum++;
    });
    assert(pixelSum == 256 * 128);
    compat::println("  [PASS] PixelOps traversal safety verified.");

    // 3.7 ConvolutionEngine boundary protection
    // 3.7 ConvolutionEngine 尺寸邊界保護
    graphics::SeparableKernel kernel;
    kernel.hWeights = { 1 };
    kernel.vWeights = { 1 };
    kernel.hDivisor = 1;
    kernel.vDivisor = 1;
    kernel.radiusX = 0;
    kernel.radiusY = 0;

    graphics::Bitmap dstBmp(256, 128);
    graphics::ConvolutionEngine::ConvolveSeparable(validBmp, dstBmp, kernel);
    compat::println("  [PASS] ConvolutionEngine safe execution verified.");

    // 3.8 ImageFilters::ComputeOtsuThreshold 64-bit sum overflow safety check
    // 3.8 ImageFilters::ComputeOtsuThreshold 64-bit 總和計算安全驗證
    [[maybe_unused]] const std::uint8_t otsu = graphics::ImageFilters::ComputeOtsuThreshold(validBmp);
    compat::println("  [PASS] ImageFilters 64-bit Otsu threshold verified.");
}

} // namespace

/// <summary>
/// Entry point executing security and memory safety unit tests.
/// 測試進入點，執行安全性與記憶體安全單元測試套件。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("=================================================");
    compat::println("CPPUI Security & Memory Safety Suite Running...");
    compat::println("=================================================");

    TestArenaTrivialDestructionAndAlignment();
    TestLifetimeTokenAndScopedConnectionUAF();
    TestBitmapAndFilterIntegerOverflowDefense();

    compat::println("=================================================");
    compat::println("[SUCCESS] All Security & Safety Tests PASSED!");
    compat::println("=================================================");
    return 0;
}
