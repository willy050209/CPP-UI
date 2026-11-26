// filepath: tests/example_features_test.cpp
/**
 * @file example_features_test.cpp
 * @brief Automated unit tests for platform switching (forced Skia), async Dispatcher
 *        execution, cardioid geometry path math, and linear gradient rasterization.
 *        平台切換 (強制 Skia)、非同步事件 (Dispatcher) 與心臟線漸層繪圖全自動單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/app/AppBuilder.hpp"
#include "ui/app/Application.hpp"
#include "ui/app/Form.hpp"
#include "ui/controls/PictureBox.hpp"
#include "ui/graphics/Brush.hpp"
#include "ui/graphics/Colors.hpp"
#include "ui/graphics/Graphics.hpp"
#include "ui/graphics/GraphicsPath.hpp"
#include "ui/graphics/Pen.hpp"
#include "ui/reactive/Signal.hpp"
#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

constexpr float PI = 3.14159265358979323846f;

/// <summary>
/// Test Form subclass for validating instantiation and properties under Skia backend.
/// 測試用 Form 衍生類別，用於驗證 Skia 後端下之實例化與屬性讀寫。
/// </summary>
class DummyTestForm final : public cppui::app::Form {
public:
    DummyTestForm() {
        SetTitle("Dummy Test Form");
        SetFormSize(400, 300);
    }
};

/// <summary>
/// Test Form subclass that closes immediately upon OnShown.
/// 測試用 Form 衍生類別，於顯示時自動關閉視窗。
/// </summary>
class AutoCloseTestForm final : public cppui::app::Form {
public:
    AutoCloseTestForm() {
        SetTitle("Auto Close Test Form");
        SetFormSize(200, 200);
    }

    auto OnShown() -> void override {
        cppui::app::Form::OnShown();
        Close();
    }
};

/// <summary>
/// 1. Verifies forced Skia/Win32 platform backend switching and AppBuilder chaining.
/// 1. 驗證平台切換 (強制使用 Skia) 與 AppBuilder 鏈式配置。
/// </summary>
static auto TestPlatformSwitchForcedSkia() -> void {
    namespace app = cppui::app;
    compat::println("[Test] 測試 1: 平台切換 (強制使用 Skia) 與 AppBuilder 配置...");

    // Save original backend
    // 保存原後端
    const app::PlatformBackend original = app::Application::GetPlatformBackend();

    // Explicitly switch to Skia
    // 顯式切換為 Skia
    app::Application::SetPlatformBackend(app::PlatformBackend::Skia);
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);

    // Explicitly switch back to Win32
    // 顯式切換回 Win32
    app::Application::SetPlatformBackend(app::PlatformBackend::Win32);
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Win32);

    // Test AppBuilder::UseSkia() chaining
    // 測試 AppBuilder::UseSkia() 鏈式調用
    auto builder = app::Application::CreateBuilder();
    builder.UseSkia();
    [[maybe_unused]] auto host = builder.Build();
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Skia);

    // Verify Form instantiation and property access under forced Skia backend
    // 測試在強制 Skia 後端下 Form 實例化與屬性存取
    [[maybe_unused]] const auto form = std::make_shared<DummyTestForm>();
    assert(form->GetTitle() == "Dummy Test Form");
    assert(form->GetFormSize().width == 400.0f);
    assert(form->GetFormSize().height == 300.0f);

    // Test AppBuilder::UseWin32() restoration
    // 測試 AppBuilder::UseWin32() 復原
    auto builder2 = app::Application::CreateBuilder();
    builder2.UseWin32();
    [[maybe_unused]] auto host2 = builder2.Build();
    assert(app::Application::GetPlatformBackend() == app::PlatformBackend::Win32);

    // Test AppHost::Run<TForm>() auto-construction when not pre-registered in Services
    // 測試 AppHost::Run<TForm>() 在未於 Services 預先註冊時能自動原地建構並成功運行
    auto autoBuilder = app::Application::CreateBuilder();
    auto autoHost = autoBuilder.Build();
    [[maybe_unused]] const std::int32_t exitCode = autoHost.Run<AutoCloseTestForm>();
    assert(exitCode == 0);

    // Restore original backend
    // 復原環境
    app::Application::SetPlatformBackend(original);
    compat::println("  ✔ 平台切換 (強制使用 Skia) 與 AppHost 自動建構驗證通過！");
}

/// <summary>
/// 2. Verifies async Dispatcher posting, thread affinity checks, Signal dispatch, and high-concurrency stress.
/// 2. 驗證非同步事件調度、執行緒親和性、Signal 跨執行緒更新與高壓並發投遞。
/// </summary>
static auto TestAsyncEventsAndDispatcher() -> void {
    namespace app = cppui::app;
    namespace reactive = cppui::reactive;
    compat::println("[Test] 測試 2: 非同步事件調度、執行緒親和性與高壓並發投遞...");

    // Verify main thread CheckAccess
    // 驗證主執行緒 CheckAccess
    assert(app::Application::CheckAccess() == true);

    // Verify background thread CheckAccess returns false
    // 驗證背景執行緒 CheckAccess 為 false
    std::atomic<bool> workerCheckedAccess{true};
    std::thread checkThread([&]() -> void {
        workerCheckedAccess = app::Application::CheckAccess();
    });
    checkThread.join();
    assert(workerCheckedAccess == false);

    // Verify single async event post
    // 驗證單次非同步事件投遞
    std::atomic<bool> taskExecuted{false};
    std::thread worker1([&]() -> void {
        app::Application::Post([&]() -> void {
            taskExecuted = true;
        });
    });
    worker1.join();

    // Not drained yet
    // 尚未 Drain
    assert(taskExecuted == false);
    app::Application::DoEvents();
    assert(taskExecuted == true);

    // Verify cross-thread Reactive Signal safe updates
    // 驗證 Reactive Signal 跨執行緒安全更新
    reactive::Signal<std::int32_t> counterSignal{0};
    std::atomic<std::int32_t> observedValue{0};

    counterSignal.Subscribe([&](const std::int32_t val) -> void {
        // Subscriber must execute on main thread
        // 訂閱者必須於主執行緒觸發
        assert(app::Application::CheckAccess() == true);
        observedValue = val;
    });

    std::thread worker2([&]() -> void {
        for (std::int32_t i = 1; i <= 5; ++i) {
            app::Application::Post([&counterSignal, i]() -> void {
                counterSignal = i;
            });
        }
    });
    worker2.join();

    app::Application::DoEvents();
    assert(counterSignal.Get() == 5);
    assert(observedValue == 5);

    // High-concurrency stress test: 10 background threads posting simultaneously
    // 高壓並發測試：10 個背景執行緒同時向 Application::Post 投遞任務
    static constexpr std::size_t THREAD_COUNT = 10;
    static constexpr std::size_t TASKS_PER_THREAD = 20;
    std::atomic<std::size_t> totalTasksProcessed{0};
    std::vector<std::thread> threadPool;
    threadPool.reserve(THREAD_COUNT);

    for (std::size_t t = 0; t < THREAD_COUNT; ++t) {
        threadPool.emplace_back([&totalTasksProcessed]() -> void {
            for (std::size_t k = 0; k < TASKS_PER_THREAD; ++k) {
                app::Application::Post([&totalTasksProcessed]() -> void {
                    totalTasksProcessed++;
                });
            }
        });
    }

    for (auto& th : threadPool) {
        if (th.joinable()) {
            th.join();
        }
    }

    app::Application::DoEvents();
    assert(totalTasksProcessed.load() == THREAD_COUNT * TASKS_PER_THREAD);

    // Contract guard: empty action must throw std::invalid_argument
    // 契約防禦：傳入空 action 應擲出 std::invalid_argument
    [[maybe_unused]] bool caughtNullPost = false;
    try {
        const std::function<void()> emptyFunc;
        app::Application::Post(emptyFunc);
    } catch (const std::invalid_argument&) {
        caughtNullPost = true;
    }
    assert(caughtNullPost);

    compat::println(
        "  ✔ 非同步事件調度、Signal 綁定與並發高壓測試 ({} 任務) 驗證通過！",
        THREAD_COUNT * TASKS_PER_THREAD
    );
}

/// <summary>
/// 3. Verifies classical cardioid and heart curve path generation and raycast hit-testing.
/// 3. 驗證心臟線與心形幾何路徑生成、閉合與射線點命中測試。
/// </summary>
static auto TestCardioidGeometryAndMath() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    compat::println("[Test] 測試 3: 心臟線幾何演算法 (Cardioid & Heart Curve) 與路徑命中...");

    const core::Point center(300.0f, 300.0f);
    const float scale = 60.0f;
    const std::uint32_t samples = 180;

    // 1. Classical cardioid curve generation
    // 1. 古典心臟線生成
    graphics::GraphicsPath cardioid;
    std::vector<core::Point> pts;
    pts.reserve(samples + 1);
    for (std::uint32_t i = 0; i <= samples; ++i) {
        const float theta = (2.0f * PI * static_cast<float>(i)) / static_cast<float>(samples);
        const float x = center.x + scale * (2.0f * std::cos(theta) - std::cos(2.0f * theta));
        const float y = center.y - scale * (2.0f * std::sin(theta) - std::sin(2.0f * theta));
        pts.push_back(core::Point(x, y));
    }
    cardioid.AddLines(pts);
    cardioid.CloseFigure();

    assert(cardioid.GetPointCount() >= samples);
    [[maybe_unused]] const core::Rect cBounds = cardioid.GetBounds();
    assert(!cBounds.IsEmpty());
    assert(cBounds.width > 100.0f && cBounds.height > 100.0f);

    // Raycast point hit test: interior hits, far exterior misses
    // 射線點命中測試：內部點應命中，遠處外部點應不命中
    assert(cardioid.IsVisible(center.x, center.y) == true);
    assert(cardioid.IsVisible(0.0f, 0.0f) == false);
    assert(cardioid.IsVisible(1000.0f, 1000.0f) == false);

    // 2. Parametric heart curve generation
    // 2. 浪漫心形線生成
    graphics::GraphicsPath heart;
    std::vector<core::Point> hpts;
    hpts.reserve(samples + 1);
    for (std::uint32_t i = 0; i <= samples; ++i) {
        const float t = (2.0f * PI * static_cast<float>(i)) / static_cast<float>(samples);
        const float sinT = std::sin(t);
        const float x = center.x + 10.0f * 16.0f * sinT * sinT * sinT;
        const float y = center.y - 10.0f * (13.0f * std::cos(t) - 5.0f * std::cos(2.0f * t) -
                                            2.0f * std::cos(3.0f * t) - std::cos(4.0f * t));
        hpts.push_back(core::Point(x, y));
    }
    heart.AddLines(hpts);
    heart.CloseFigure();

    assert(heart.GetPointCount() >= samples);
    [[maybe_unused]] const core::Rect hBounds = heart.GetBounds();
    assert(!hBounds.IsEmpty());
    assert(heart.IsVisible(center.x, center.y) == true);
    assert(heart.IsVisible(0.0f, 0.0f) == false);

    compat::println("  ✔ 心臟線與心形幾何路徑生成、閉合與射線點命中測試驗證通過！");
}

/// <summary>
/// 4. Verifies LinearGradientBrush color interpolation and cardioid path rasterization.
/// 4. 驗證 LinearGradientBrush 色彩插值與心臟線點陣繪圖光柵化。
/// </summary>
static auto TestLinearGradientAndRasterization() -> void {
    namespace core = cppui::core;
    namespace graphics = cppui::graphics;
    namespace controls = cppui::controls;
    compat::println("[Test] 測試 4: LinearGradientBrush 色彩插值與 Graphics 光柵化繪製...");

    // 1. LinearGradientBrush::GetColorAt numeric precision
    // 1. 測試 LinearGradientBrush::GetColorAt 數值精度
    const core::Point p1(0.0f, 0.0f);
    const core::Point p2(100.0f, 0.0f);
    const core::Color red(255, 0, 0, 255);
    const core::Color blue(0, 0, 255, 255);

    const graphics::LinearGradientBrush brush(p1, p2, red, blue);
    assert(brush.GetStartColor() == red);
    assert(brush.GetEndColor() == blue);

    compat::println("    [Debug] Checking GetColorAt...");
    [[maybe_unused]] const core::Color atStart = brush.GetColorAt(core::Point(0.0f, 0.0f));
    assert(atStart.r == 255 && atStart.g == 0 && atStart.b == 0);

    [[maybe_unused]] const core::Color atEnd = brush.GetColorAt(core::Point(100.0f, 0.0f));
    assert(atEnd.r == 0 && atEnd.g == 0 && atEnd.b == 255);

    [[maybe_unused]] const core::Color atMid = brush.GetColorAt(core::Point(50.0f, 0.0f));
    assert(std::abs(static_cast<std::int32_t>(atMid.r) - 127) <= 2);
    assert(atMid.g == 0);
    assert(std::abs(static_cast<std::int32_t>(atMid.b) - 127) <= 2);

    [[maybe_unused]] const core::Color atBefore = brush.GetColorAt(core::Point(-50.0f, 0.0f));
    assert(atBefore.r == 255 && atBefore.b == 0);
    [[maybe_unused]] const core::Color atAfter = brush.GetColorAt(core::Point(150.0f, 0.0f));
    assert(atAfter.r == 0 && atAfter.b == 255);

    compat::println("    [Debug] Rendering rasterization...");
    const auto bmp = std::make_shared<graphics::Bitmap>(200, 200);
    graphics::Graphics g = graphics::Graphics::FromImage(bmp);

    const core::Color bg(10, 10, 10, 255);
    g.Clear(bg);

    graphics::GraphicsPath path;
    const core::Point center(100.0f, 100.0f);
    std::vector<core::Point> pts;
    for (std::uint32_t i = 0; i <= 90; ++i) {
        const float theta = (2.0f * PI * static_cast<float>(i)) / 90.0f;
        const float x = center.x + 20.0f * (2.0f * std::cos(theta) - std::cos(2.0f * theta));
        const float y = center.y - 20.0f * (2.0f * std::sin(theta) - std::sin(2.0f * theta));
        pts.push_back(core::Point(x, y));
    }
    path.AddLines(pts);
    path.CloseFigure();

    const graphics::LinearGradientBrush pathBrush(core::Point(100.0f, 50.0f), core::Point(100.0f, 150.0f), red, blue);
    g.FillPath(pathBrush, path);

    const graphics::Pen outlinePen(graphics::Colors::White, 2.0f);
    g.DrawPath(outlinePen, path);
    g.Flush();

    const core::Color innerColor = bmp->GetPixel(80, 100);
    compat::println(
        "    [Debug] innerColor at (80, 100): R={}, G={}, B={}, A={}",
        innerColor.r, innerColor.g, innerColor.b, innerColor.a
    );
    const core::Color innerColor100 = bmp->GetPixel(100, 100);
    compat::println(
        "    [Debug] innerColor at (100, 100): R={}, G={}, B={}, A={}",
        innerColor100.r, innerColor100.g, innerColor100.b, innerColor100.a
    );

    assert(innerColor != bg);
    assert(innerColor.r > 0 || innerColor.b > 0);

    const core::Color cornerColor = bmp->GetPixel(5, 5);
    compat::println(
        "    [Debug] cornerColor at (5, 5): R={}, G={}, B={}, A={}",
        cornerColor.r, cornerColor.g, cornerColor.b, cornerColor.a
    );
    assert(cornerColor == bg);

    const auto pictureBox = std::make_shared<controls::PictureBox>(bmp);
    assert(pictureBox->GetImage() == bmp);
    pictureBox->SetSizeMode(graphics::PictureBoxSizeMode::Zoom);
    assert(pictureBox->GetSizeMode() == graphics::PictureBoxSizeMode::Zoom);

    pictureBox->Measure(core::Size(400.0f, 400.0f));
    const core::Size desired = pictureBox->GetDesiredSize();
    compat::println("    [Debug] PictureBox desired size: {}x{}", desired.width, desired.height);
    assert(desired.width > 0.0f && desired.height > 0.0f);

    compat::println("  ✔ LinearGradientBrush 色彩插值與心臟線點陣繪圖光柵化驗證通過！");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Example Features & Drawing Verification     ");
    compat::println("==========================================================");

    TestPlatformSwitchForcedSkia();
    TestAsyncEventsAndDispatcher();
    TestCardioidGeometryAndMath();
    TestLinearGradientAndRasterization();

    compat::println("==========================================================");
    compat::println(" ✔ 全部範例功能與繪圖演算法單元測試 100% 順利通過！       ");
    compat::println("==========================================================");
    return 0;
}
