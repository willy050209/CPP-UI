// filepath: examples/m1_window_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 1 demo illustrating platform window creation, event loop, and rendering context.
 *        Milestone 1 展示範例，示範平台原生視窗建立、事件迴圈與渲染後端 Context。
 */

#include "../../src/rendering/backend/SkiaRenderContext.hpp"
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/RunLoop.hpp"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>

/// <summary>
/// Application entry point for the Milestone 1 window and render backend demonstration.
/// Milestone 1 視窗與渲染後端示範程式進入點。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace core = cppui::core;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;

    compat::println("========================================================");
    compat::println(" CPPUI Milestone 1: Platform Window & Render Backend Demo");
    compat::println("========================================================");

    // 1. Create native platform window / 1. 建立平台原生視窗
    pal::WindowDesc desc;
    desc.title = "CPPUI M1 - Window & Render Backend Demo";
    desc.width = 800;
    desc.height = 600;
    desc.resizable = true;

    auto window = pal::PlatformWindowFactory::Create(desc);
    if (!window) {
        compat::println(stderr, "Failed to create platform window!");
        return -1;
    }

    // 2. Create render backend context / 2. 建立渲染後端 Context
    auto renderContext = std::make_unique<rendering::SkiaRenderContext>();
    const core::Size fbSize = window->GetFramebufferSize();
    if (!renderContext->Init(
            window->GetNativeHandle(),
            static_cast<std::uint32_t>(fbSize.width),
            static_cast<std::uint32_t>(fbSize.height))) {
        compat::println(stderr, "Failed to initialize render context!");
        return -1;
    }

    // Interactive state tracking / 狀態追蹤
    float dpiScale = window->GetDpiScale();
    core::Point mouseLogicalPos(400.0f, 300.0f);
    core::Point mousePhysicalPos(400.0f * dpiScale, 300.0f * dpiScale);
    bool isMouseDown = false;
    std::uint32_t currentWidth = static_cast<std::uint32_t>(fbSize.width);
    std::uint32_t currentHeight = static_cast<std::uint32_t>(fbSize.height);

    // 3. Configure raw input and window event callback / 3. 設定事件監聽回呼
    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        switch (e.type) {
            case pal::RawEventType::MouseMove:
                mouseLogicalPos = e.mouse.position;
                mousePhysicalPos = e.mouse.physicalPosition;
                break;
            case pal::RawEventType::MouseDown:
                isMouseDown = true;
                mouseLogicalPos = e.mouse.position;
                mousePhysicalPos = e.mouse.physicalPosition;
                compat::println("[Event] MouseDown at Logical ({:.1f}, {:.1f}), Physical ({:.1f}, {:.1f})",
                                mouseLogicalPos.x, mouseLogicalPos.y, mousePhysicalPos.x, mousePhysicalPos.y);
                break;
            case pal::RawEventType::MouseUp:
                isMouseDown = false;
                mouseLogicalPos = e.mouse.position;
                mousePhysicalPos = e.mouse.physicalPosition;
                compat::println("[Event] MouseUp at Logical ({:.1f}, {:.1f}), Physical ({:.1f}, {:.1f})",
                                mouseLogicalPos.x, mouseLogicalPos.y, mousePhysicalPos.x, mousePhysicalPos.y);
                break;
            case pal::RawEventType::WindowResize:
                currentWidth = e.window.width;
                currentHeight = e.window.height;
                dpiScale = e.window.dpiScale;
                renderContext->Resize(currentWidth, currentHeight);
                compat::println("[Event] Window resized to {}x{} (DPI scale: {:.2f})",
                                currentWidth, currentHeight, dpiScale);
                break;
            case pal::RawEventType::KeyDown:
                if (e.key.virtualKey == 27) { // VK_ESCAPE
                    compat::println("[Event] ESC pressed -> Closing window");
                    window->Close();
                }
                break;
            case pal::RawEventType::WindowClose:
                compat::println("[Event] Window close requested");
                window->Close();
                break;
            default:
                break;
        }
    });

    // 4. Create and start RunLoop / 4. 建立並啟動 RunLoop
    pal::RunLoop loop;
    loop.AttachWindow(window);

    const auto startTime = std::chrono::steady_clock::now();
    std::uint64_t frameCount = 0;
    auto lastFpsTime = startTime;

    loop.SetRenderCallback([&]() -> void {
        const auto now = std::chrono::steady_clock::now();
        const float elapsedSeconds = std::chrono::duration<float>(now - startTime).count();

        // Calculate and log FPS every second / 幀率計算
        frameCount++;
        const float fpsElapsed = std::chrono::duration<float>(now - lastFpsTime).count();
        if (fpsElapsed >= 1.0f) {
            const float fps = static_cast<float>(frameCount) / fpsElapsed;
            compat::println("[FPS] Current frame rate: {:.2f}", fps);
            frameCount = 0;
            lastFpsTime = now;
        }

        // Begin rendering on the physical framebuffer / 開始渲染 (在物理 Framebuffer 上作圖)
        rendering::IRenderTarget* const target = renderContext->BeginFrame();
        if (target) {
            // Clear background (dark slate) / 背景清屏 (深灰藍)
            target->Clear(core::Color(25, 28, 36, 255));

            // Draw DPI-scaled top status header bar / 繪製頂部狀態列色塊 (SteelBlue，高度依 DPI 自適應)
            const float headerHeight = 40.0f * dpiScale;
            target->FillRect(
                core::Rect(0.0f, 0.0f, static_cast<float>(currentWidth), headerHeight),
                core::Colors::SteelBlue);

            // Draw animated bouncing block driven by sine wave / 繪製動態跳動色塊 (以 Sin 函數驅動)
            const float animOffset = std::sin(elapsedSeconds * 3.0f) * (100.0f * dpiScale);
            const core::Rect animRect(
                100.0f * dpiScale,
                (150.0f * dpiScale) + animOffset,
                120.0f * dpiScale,
                80.0f * dpiScale);
            target->FillRect(animRect, core::Color(220, 80, 50, 255));

            // Draw centered showcase card panel / 繪製中心展示面板 (卡片樣式)
            const float cardW = 300.0f * dpiScale;
            const float cardH = 200.0f * dpiScale;
            const float cardX = (static_cast<float>(currentWidth) - cardW) * 0.5f;
            const float cardY = (static_cast<float>(currentHeight) - cardH) * 0.5f;
            target->FillRect(core::Rect(cardX, cardY, cardW, cardH), core::Color(45, 52, 64, 255));

            // Draw cursor feedback rectangle centered on physical mouse coordinates / 繪製跟隨滑鼠的游標反饋矩形 (使用物理像素座標，精準對齊滑鼠)
            const float cursorSize = (isMouseDown ? 36.0f : 24.0f) * dpiScale;
            const core::Color cursorColor = isMouseDown
                ? core::Color(255, 60, 60, 255)
                : core::Color(60, 220, 100, 255);
            const core::Rect cursorRect(
                mousePhysicalPos.x - cursorSize * 0.5f,
                mousePhysicalPos.y - cursorSize * 0.5f,
                cursorSize,
                cursorSize);
            target->FillRect(cursorRect, cursorColor);
        }

        renderContext->EndFrame();

        // Request continuous redraw for smooth animation / 連續請求下一幀重繪以維持流暢動畫
        loop.RequestRedraw();
    });

    compat::println("Starting RunLoop. Press ESC or close the window to exit.");
    loop.Run();

    renderContext->Destroy();
    compat::println("RunLoop exited cleanly. Demo finished.");
    return 0;
}
