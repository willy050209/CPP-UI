// filepath: tests/skia_backend_test.cpp
/**
 * @file skia_backend_test.cpp
 * @brief Unit tests for the Skia rendering backend lifecycle, dual-engine fallback, geometry drawing, and frame replay.
 *        Skia 渲染後端生命週期、雙引擎回退、幾何繪製與幀重播單元測試。
 */

#include <cassert>
#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"
#include "../src/rendering/backend/SkiaRenderContext.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "PixelParityTestUtils.hpp"

/// <summary>
/// Entry point executing Skia rendering backend and dual-backend pixel parity unit tests.
/// 測試進入點，執行 Skia 渲染後端與雙後端像素一致性單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Skia Rendering Backend & Dual-Engine Test   ");
    compat::println("==========================================================");

    // 1. Initialize SkiaRenderContext
    // 1. 初始化 SkiaRenderContext
    rendering::SkiaRenderContext ctx;
    [[maybe_unused]] const bool initOk = ctx.Init(nullptr, 400, 300);
    assert(initOk);
    compat::println("[PASS] SkiaRenderContext Init (Skia active: {})", ctx.IsSkiaActive());

    // 2. Test BeginFrame and RenderTarget interface
    // 2. 測試 BeginFrame 與 RenderTarget 介面
    rendering::IRenderTarget* target = ctx.BeginFrame();
    assert(target != nullptr);
    assert(target->GetWidth() == 400);
    assert(target->GetHeight() == 300);

    target->Clear(core::Color(0, 0, 128, 255));
    target->FillRect(core::Rect(20.0f, 20.0f, 100.0f, 60.0f), core::Color(255, 215, 0, 255));

    ctx.EndFrame();
    compat::println("[PASS] BeginFrame, Clear, FillRect & EndFrame");

    // 3. Test DisplayList playback to Skia/Fallback RenderTarget
    // 3. 測試 DisplayList 重播至 Skia/Fallback RenderTarget
    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);
    dc.PushClip(core::Rect(0, 0, 400, 300));
    dc.DrawRectangle(core::Rect(10, 10, 50, 50), core::Colors::Red);
    dc.DrawRoundedRectangle(core::Rect(70, 10, 50, 50), 8.0f, core::Colors::Green);
    dc.DrawLine(core::Point(0, 0), core::Point(100, 100), core::Colors::White, 2.0f);
    dc.PopClip();

    target = ctx.BeginFrame();
    assert(target != nullptr);
    rendering::DisplayListRenderer renderer;
    const rendering::RenderStats stats = renderer.Render(dl, target);
    assert(stats.renderedOps >= 3);
    ctx.EndFrame();
    compat::println("[PASS] DisplayListRenderer playback on RenderTarget (RenderedOps: {})", stats.renderedOps);

    // 4. Test Resize geometry adjustment
    // 4. 測試 Resize 幾何調整
    ctx.Resize(600, 450);
    target = ctx.BeginFrame();
    assert(target != nullptr);
    assert(target->GetWidth() == 600);
    assert(target->GetHeight() == 450);
    ctx.EndFrame();
    compat::println("[PASS] Resize to 600x450");

    // 5. Cross-backend pixel and geometry parity contract test
    // 5. 跨後端像素與幾何一致性契約測試 (Pixel Parity & Contract Test)
    compat::println("[Test 5] Dual-Backend Cross-Rendering Parity (PSNR / SSIM)...");
    {
        constexpr std::uint32_t kParityW = 200;
        constexpr std::uint32_t kParityH = 200;

        // Initialize software render target
        // 初始化軟體渲染目標
        rendering::SoftwareRenderTarget swTarget;
        swTarget.Resize(kParityW, kParityH);
        swTarget.Clear(core::Colors::Black);

        // Resize SkiaContext to the same dimensions
        // 調整 SkiaContext 至相同大小
        ctx.Resize(kParityW, kParityH);
        rendering::IRenderTarget* const skiaFrameTarget = ctx.BeginFrame();
        assert(skiaFrameTarget != nullptr);
        skiaFrameTarget->Clear(core::Colors::Black);

        // Build a DisplayList containing rectangles, rounded rectangles, lines, and clips
        // 構建包含幾何、圓角、線條與裁切之 DisplayList
        rendering::DisplayList parityDl;
        rendering::DrawingContext parityDc(parityDl);
        parityDc.PushClip(core::Rect(10.0f, 10.0f, 180.0f, 180.0f));
        parityDc.DrawRectangle(core::Rect(20.0f, 20.0f, 80.0f, 60.0f), core::Color(100, 149, 237, 255));
        parityDc.DrawRoundedRectangle(core::Rect(110.0f, 20.0f, 60.0f, 60.0f), 10.0f, core::Color(255, 140, 0, 255));
        parityDc.DrawLine(core::Point(20.0f, 100.0f), core::Point(180.0f, 160.0f), core::Color(50, 205, 50, 255), 3.0f);
        parityDc.PopClip();

        // Replay the same DisplayList across both backends
        // 雙後端重播同一份 DisplayList
        rendering::DisplayListRenderer dlRenderer;
        const rendering::RenderStats skiaStats = dlRenderer.Render(parityDl, skiaFrameTarget);
        [[maybe_unused]] const rendering::RenderStats swStats = dlRenderer.Render(parityDl, &swTarget);

        assert(skiaStats.totalOps == swStats.totalOps);
        assert(skiaStats.renderedOps == swStats.renderedOps);
        assert(skiaStats.culledOps == swStats.culledOps);

        ctx.EndFrame();

        // Extract output pixel buffers from both backends
        // 提取雙後端輸出像素緩衝區
        const compat::span<const std::uint32_t> swSpan = swTarget.GetPixelSpan();
        const compat::span<const std::uint32_t> skiaSpan(skiaFrameTarget->GetPixelBuffer(), kParityW * kParityH);

        const double minPsnr = ctx.IsSkiaActive() ? 30.0 : 100.0;
        const double minSsim = ctx.IsSkiaActive() ? 0.95 : 1.0;

        const cppui::test::ParityResult parity = cppui::test::PixelParityTestUtils::VerifyParity(
            swSpan, skiaSpan, kParityW, kParityH, minPsnr, minSsim
        );

        compat::println("  [PASS] Op Count Parity: total={}, rendered={}, culled={}",
                        skiaStats.totalOps, skiaStats.renderedOps, skiaStats.culledOps);
        compat::println("  [PASS] Pixel Parity Metric: MSE={:.4f}, PSNR={:.2f} dB (>= {:.1f}), SSIM={:.4f} (>= {:.2f})",
                        parity.mse, parity.psnr, minPsnr, parity.ssim, minSsim);
        assert(parity.passed);
    }

    // 6. Destroy rendering context
    // 6. 釋放環境
    ctx.Destroy();
    compat::println("[PASS] SkiaRenderContext Destroy");

    compat::println("[CPPUI Test] All Skia backend tests passed successfully!");
    return 0;
}
