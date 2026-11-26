// filepath: examples/m2_displaylist_demo/main.cpp
/**
 * @file main.cpp
 * @brief Milestone 2 demo illustrating DisplayList command stream recording and rendering.
 *        Milestone 2 展示範例，示範 DisplayList 命令串流錄製與重播渲染管線。
 */

#include "../../src/rendering/backend/SkiaRenderContext.hpp"
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/RunLoop.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>

/// <summary>
/// Application entry point demonstrating two-phase DisplayList recording and playback.
/// 應用程式進入點，展示兩階段 DisplayList 錄製與重播渲染流程。
/// </summary>
/// <returns>Process exit code. / 處理程序結束代碼。</returns>
int main() {
    namespace core = cppui::core;
    namespace pal = cppui::pal;
    namespace rendering = cppui::rendering;

    compat::println("================================================================");
    compat::println(" CPPUI Milestone 2: DisplayList & Canvas Command Recording Demo");
    compat::println("================================================================");

    // 1. Create window / 1. 建立視窗
    pal::WindowDesc desc;
    desc.title = "CPPUI M2 - DisplayList Command Stream Demo";
    desc.width = 960;
    desc.height = 640;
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

    // 3. Create DisplayList, DrawingContext, and Renderer / 3. 建立 DisplayList、DrawingContext 與 Renderer
    rendering::DisplayList displayList;
    rendering::DrawingContext dc(displayList);
    rendering::DisplayListRenderer renderer;

    // Interactive state tracking / 狀態追蹤
    float dpiScale = window->GetDpiScale();
    core::Point mousePos(400.0f * dpiScale, 300.0f * dpiScale);
    bool isMouseDown = false;
    std::uint32_t currentWidth = static_cast<std::uint32_t>(fbSize.width);
    std::uint32_t currentHeight = static_cast<std::uint32_t>(fbSize.height);

    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        switch (e.type) {
            case pal::RawEventType::MouseMove:
                mousePos = e.mouse.physicalPosition;
                break;
            case pal::RawEventType::MouseDown:
                isMouseDown = true;
                mousePos = e.mouse.physicalPosition;
                break;
            case pal::RawEventType::MouseUp:
                isMouseDown = false;
                mousePos = e.mouse.physicalPosition;
                break;
            case pal::RawEventType::WindowResize:
                currentWidth = e.window.width;
                currentHeight = e.window.height;
                dpiScale = e.window.dpiScale;
                renderContext->Resize(currentWidth, currentHeight);
                compat::println("[Event] Resized to {}x{} (DPI scale: {:.2f})", currentWidth, currentHeight, dpiScale);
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

    // 4. Configure RunLoop / 4. 建立事件循環
    pal::RunLoop loop;
    loop.AttachWindow(window);

    const auto startTime = std::chrono::steady_clock::now();
    std::uint64_t frameCount = 0;
    auto lastFpsTime = startTime;

    loop.SetRenderCallback([&]() -> void {
        const auto now = std::chrono::steady_clock::now();
        const float elapsedSeconds = std::chrono::duration<float>(now - startTime).count();

        // Compute FPS and DisplayList stats / 計算 FPS
        frameCount++;
        const float fpsElapsed = std::chrono::duration<float>(now - lastFpsTime).count();
        if (fpsElapsed >= 1.0f) {
            const float fps = static_cast<float>(frameCount) / fpsElapsed;
            compat::println("[FPS] {:.2f} | DisplayList Ops: {} | Memory: {:.1f} KB",
                            fps, displayList.GetOpCount(), static_cast<double>(displayList.GetTotalBytes()) / 1024.0);
            frameCount = 0;
            lastFpsTime = now;
        }

        // Phase 1: Scalar command recording (GPU-agnostic) / 階段一：純量命令錄製 (Recording Phase) - 完全不觸碰底層 GPU
        displayList.Clear();

        // 1. Fullscreen dark slate background / 1. 全螢幕深色背景 (Dark Slate)
        dc.DrawRectangle(
            core::Rect(0.0f, 0.0f, static_cast<float>(currentWidth), static_cast<float>(currentHeight)),
            core::Color(18, 20, 26, 255));

        // 2. Top navigation bar with bottom divider / 2. 頂部導覽列 (帶底部線段分割)
        const float navHeight = 48.0f * dpiScale;
        dc.DrawRectangle(core::Rect(0.0f, 0.0f, static_cast<float>(currentWidth), navHeight), core::Color(28, 32, 42, 255));
        dc.DrawLine(
            core::Point(0.0f, navHeight),
            core::Point(static_cast<float>(currentWidth), navHeight),
            core::Color(45, 52, 68, 255),
            1.0f * dpiScale);

        // 3. Left rounded sidebar card / 3. 左側側邊欄圓角卡片
        const float sidebarWidth = 220.0f * dpiScale;
        dc.DrawRoundedRectangle(
            core::Rect(
                16.0f * dpiScale,
                navHeight + 16.0f * dpiScale,
                sidebarWidth,
                static_cast<float>(currentHeight) - navHeight - 32.0f * dpiScale),
            12.0f * dpiScale,
            core::Color(24, 28, 38, 255));

        // 4. Main content rounded panel / 4. 主內容區圓角面板
        const float mainX = sidebarWidth + 32.0f * dpiScale;
        const float mainY = navHeight + 16.0f * dpiScale;
        const float mainW = static_cast<float>(currentWidth) - mainX - 16.0f * dpiScale;
        const float mainH = static_cast<float>(currentHeight) - mainY - 32.0f * dpiScale;
        dc.DrawRoundedRectangle(core::Rect(mainX, mainY, mainW, mainH), 12.0f * dpiScale, core::Color(30, 35, 48, 255));

        // 5. Clipped viewport demo with animated box / 5. 局部剪裁視窗示範 (Clip Region + 內部動態動畫)
        const float clipBoxX = mainX + 24.0f * dpiScale;
        const float clipBoxY = mainY + 24.0f * dpiScale;
        const float clipBoxW = 280.0f * dpiScale;
        const float clipBoxH = 180.0f * dpiScale;

        dc.DrawRectangle(core::Rect(clipBoxX, clipBoxY, clipBoxW, clipBoxH), core::Color(12, 14, 18, 255));

        {
            // Constrain drawing inside the clip rectangle via RAII AutoClip / 使用 RAII AutoClip 將繪圖約束在剪裁視窗內部
            const rendering::DrawingContext::AutoClip clipGuard(
                dc, core::Rect(clipBoxX, clipBoxY, clipBoxW, clipBoxH));

            // Oscillating block clipped at boundaries / 在剪裁區內部繪製動態往復跳動的彩色方塊 (超出邊界處將自動被裁剪)
            const float animOffset = std::sin(elapsedSeconds * 4.0f) * (180.0f * dpiScale);
            const core::Rect dynamicRect(
                clipBoxX + (clipBoxW * 0.5f) - (40.0f * dpiScale) + animOffset,
                clipBoxY + 30.0f * dpiScale,
                80.0f * dpiScale,
                60.0f * dpiScale);
            dc.DrawRoundedRectangle(dynamicRect, 8.0f * dpiScale, core::Color(230, 75, 60, 255));

            // Horizontal reference guide line / 繪製輔助水平指示線
            dc.DrawLine(
                core::Point(clipBoxX - 50.0f, clipBoxY + 120.0f * dpiScale),
                core::Point(clipBoxX + clipBoxW + 50.0f, clipBoxY + 120.0f * dpiScale),
                core::Colors::Green,
                2.0f * dpiScale);
        }

        // 6. Translucent overlay layer (Opacity stack demo) / 6. 半透明透明度疊加層 (Opacity Stack 示範)
        {
            const rendering::DrawingContext::AutoOpacity opacityGuard(dc, 0.65f);
            const float hudX = mainX + 330.0f * dpiScale;
            const float hudY = mainY + 24.0f * dpiScale;
            dc.DrawRoundedRectangle(
                core::Rect(hudX, hudY, 240.0f * dpiScale, 180.0f * dpiScale),
                10.0f * dpiScale,
                core::Color(70, 130, 180, 255));
        }

        // 7. Mouse-tracking cursor feedback rectangle / 7. 跟隨滑鼠的游標反饋矩形 (精準對齊滑鼠中心)
        const float cursorSize = (isMouseDown ? 36.0f : 24.0f) * dpiScale;
        const core::Color cursorColor = isMouseDown
            ? core::Color(255, 60, 60, 255)
            : core::Color(60, 220, 100, 255);
        dc.DrawRoundedRectangle(
            core::Rect(
                mousePos.x - cursorSize * 0.5f,
                mousePos.y - cursorSize * 0.5f,
                cursorSize,
                cursorSize),
            4.0f * dpiScale,
            cursorColor);

        // Phase 2: Playback and presentation / 階段二：重播與 GPU 呈現 (Playback Phase)
        rendering::IRenderTarget* const target = renderContext->BeginFrame();
        if (target) {
            renderer.Render(displayList, target);
        }
        renderContext->EndFrame();

        loop.RequestRedraw();
    });

    compat::println("Starting RunLoop. Press ESC or close the window to exit.");
    loop.Run();

    renderContext->Destroy();
    compat::println("RunLoop exited cleanly. Demo finished.");
    return 0;
}
