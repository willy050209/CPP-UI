// filepath: tests/dpi_scaling_test.cpp
/**
 * @file dpi_scaling_test.cpp
 * @brief Unit tests for high-DPI rendering scaling ratios and proportional layout projection (150%, 200%).
 *        High-DPI 渲染縮放比例與排版等比放大單元測試 (125%, 150%, 200%)。
 */

#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace {

/// <summary>
/// Compares two 32-bit ARGB colors for exact bit equality.
/// 比較兩個 32 位元 ARGB 色彩值是否完全相等。
/// </summary>
COMPAT_NODISCARD COMPAT_CONSTEXPR_14 auto ColorsMatch(
    const std::uint32_t argb1,
    const std::uint32_t argb2
) noexcept -> bool {
    return argb1 == argb2;
}

} // anonymous namespace

int main() {
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] High-DPI Scaling & Rendering Pipeline Test  ");
    compat::println("==========================================================");

    // -------------------------------------------------------------------------
    // [Test 1] IRenderTarget & SoftwareRenderTarget DPI Scale Configuration
    // [測試 1] IRenderTarget 與 SoftwareRenderTarget DPI 縮放比例配置
    // -------------------------------------------------------------------------
    compat::println("[Test 1] IRenderTarget & SoftwareRenderTarget DPI Scale Configuration...");
    {
        rendering::SoftwareRenderTarget target;
        assert(target.GetDpiScale() == 1.0f);

        target.SetDpiScale(1.5f);
        assert(std::abs(target.GetDpiScale() - 1.5f) < 0.0001f);

        target.SetDpiScale(2.0f);
        assert(std::abs(target.GetDpiScale() - 2.0f) < 0.0001f);

        // Defensive guard: non-positive values safely fall back to 1.0f
        // 防禦性邊界：非正值自動安全回退為 1.0f
        target.SetDpiScale(0.0f);
        assert(target.GetDpiScale() == 1.0f);

        target.SetDpiScale(-3.5f);
        assert(target.GetDpiScale() == 1.0f);

        compat::println("  [PASS] Target DPI configuration and defensive fallback verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] High-DPI 1.5x (150% DPI) Scaling Projection
    // [測試 2] High-DPI 1.5x (150% DPI) 縮放投影
    // -------------------------------------------------------------------------
    compat::println("[Test 2] High-DPI 1.5x (150% DPI) Scaling Projection...");
    {
        // Physical framebuffer size is 150x150
        // 物理 Framebuffer 大小為 150x150
        rendering::SoftwareRenderTarget target;
        target.Resize(150, 150);
        target.Clear(core::Colors::Black);
        target.SetDpiScale(1.5f);

        // Draw a 100x100 DIP red rectangle
        // 繪製 100x100 DIP 的紅色矩形
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        dc.DrawRectangle(core::Rect(0, 0, 100, 100), core::Colors::Red);

        rendering::DisplayListRenderer renderer;
        [[maybe_unused]] const rendering::RenderStats stats = renderer.Render(dl, &target);
        assert(stats.renderedOps == 1);

        [[maybe_unused]] const std::uint32_t* const pixels = target.GetPixelBuffer();
        [[maybe_unused]] const std::uint32_t redArgb = core::Colors::Red.ToArgb();

        // Check top-left (0, 0)
        // 驗證左上角 (0, 0)
        assert(ColorsMatch(pixels[0], redArgb));

        // Check center (75, 75)
        // 驗證中心點 (75, 75)
        assert(ColorsMatch(pixels[static_cast<std::size_t>(75) * 150U + 75U], redArgb));

        // Check physical pixel (140, 140), outside 1.0x range but inside 1.5x projected range
        // 驗證 1.0x 範圍之外、但在 1.5x 縮放範圍之內的物理像素 (140, 140)
        assert(ColorsMatch(pixels[static_cast<std::size_t>(140) * 150U + 140U], redArgb));
        assert(ColorsMatch(pixels[static_cast<std::size_t>(149) * 150U + 149U], redArgb));

        compat::println("  [PASS] 100x100 DIP rectangle correctly projected to 150x150 physical pixels.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] High-DPI 2.0x (200% DPI) Scaling & Precision Boundaries
    // [測試 3] High-DPI 2.0x (200% DPI) 縮放與精度邊界
    // -------------------------------------------------------------------------
    compat::println("[Test 3] High-DPI 2.0x (200% DPI) Scaling & Precision Boundaries...");
    {
        // Physical framebuffer size is 200x200
        // 物理 Framebuffer 大小為 200x200
        rendering::SoftwareRenderTarget target;
        target.Resize(200, 200);
        target.Clear(core::Colors::Black);
        target.SetDpiScale(2.0f);

        // Draw 80x80 DIP blue rectangle at logical (10, 10) -> physical [20..180] x [20..180]
        // 在邏輯坐標 (10, 10) 繪製 80x80 DIP 的藍色矩形，經 2.0x 投影後物理範圍為 [20..180]
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        dc.DrawRectangle(core::Rect(10, 10, 80, 80), core::Colors::Blue);

        rendering::DisplayListRenderer renderer;
        renderer.Render(dl, &target);

        [[maybe_unused]] const std::uint32_t* const pixels = target.GetPixelBuffer();
        [[maybe_unused]] const std::uint32_t blueArgb = core::Colors::Blue.ToArgb();
        [[maybe_unused]] const std::uint32_t blackArgb = core::Colors::Black.ToArgb();

        // Outside top-left boundary (15, 15) -> black
        // 邊界外側檢查 (15, 15) -> 物理應為黑色
        assert(ColorsMatch(pixels[static_cast<std::size_t>(15) * 200U + 15U], blackArgb));

        // Inside top-left boundary (25, 25) -> blue
        // 邊界內側檢查 (25, 25) -> 物理應為藍色
        assert(ColorsMatch(pixels[static_cast<std::size_t>(25) * 200U + 25U], blueArgb));

        // Center (100, 100) -> blue
        // 中心點 (100, 100) -> 物理應為藍色
        assert(ColorsMatch(pixels[static_cast<std::size_t>(100) * 200U + 100U], blueArgb));

        // Inside bottom-right boundary (175, 175) -> blue
        // 右下角邊界內側 (175, 175) -> 物理應為藍色
        assert(ColorsMatch(pixels[static_cast<std::size_t>(175) * 200U + 175U], blueArgb));

        // Outside bottom-right boundary (185, 185) -> black
        // 右下角邊界外側 (185, 185) -> 物理應為黑色
        assert(ColorsMatch(pixels[static_cast<std::size_t>(185) * 200U + 185U], blackArgb));

        compat::println("  [PASS] 2.0x High-DPI boundary alignment and precision verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] High-DPI Rounded Rectangle & Line Scaling
    // [測試 4] High-DPI 圓角矩形與線段縮放
    // -------------------------------------------------------------------------
    compat::println("[Test 4] High-DPI Rounded Rectangle & Line Scaling...");
    {
        rendering::SoftwareRenderTarget target;
        target.Resize(200, 200);
        target.Clear(core::Colors::Black);
        target.SetDpiScale(2.0f);

        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        // Rounded rect 50x50 DIP, radius 10 DIP
        // 圓角矩形 50x50 DIP, 半徑 10 DIP
        dc.DrawRoundedRectangle(core::Rect(5, 5, 50, 50), 10.0f, core::Colors::Green);
        // Horizontal line: y=80, x=[0..50], width=2 DIP
        // 水平直線: y=80, x=[0..50], 寬度=2 DIP
        dc.DrawLine(core::Point(0, 80), core::Point(50, 80), core::Colors::Yellow, 2.0f);

        rendering::DisplayListRenderer renderer;
        [[maybe_unused]] const rendering::RenderStats stats = renderer.Render(dl, &target);
        assert(stats.renderedOps == 2);

        [[maybe_unused]] const std::uint32_t* const pixels = target.GetPixelBuffer();
        [[maybe_unused]] const std::uint32_t greenArgb = core::Colors::Green.ToArgb();
        [[maybe_unused]] const std::uint32_t yellowArgb = core::Colors::Yellow.ToArgb();

        // Rounded rect center: DIP (30, 30) -> physical (60, 60)
        // 圓角矩形中心點: DIP (30, 30) -> 物理 (60, 60)
        assert(ColorsMatch(pixels[static_cast<std::size_t>(60) * 200U + 60U], greenArgb));

        // Horizontal line: DIP y=80, x=25 -> physical y=160, x=50
        // 水平線: DIP y=80, x=25 -> 物理 y=160, x=50
        assert(ColorsMatch(pixels[static_cast<std::size_t>(160) * 200U + 50U], yellowArgb));

        compat::println("  [PASS] Rounded rectangle and line operations correctly scaled.");
    }

    compat::println("All High-DPI Scaling & Rendering tests passed successfully!");
    return 0;
}
