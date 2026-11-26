// filepath: tests/display_list_test.cpp
/**
 * @file display_list_test.cpp
 * @brief Unit tests for LinearArena memory alignment, DisplayList recording and traversal,
 *        DisplayListRenderer clipping/culling, pixel parity contracts, and 50k-op benchmark.
 *        LinearArena 記憶體對齊、DisplayList 指令錄製、遍歷與渲染器單元測試。
 */

#include "PixelParityTestUtils.hpp"
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/rendering/DrawOp.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/LinearArena.hpp"
#include "ui/text/Font.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>

int main() {
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;
    namespace test = cppui::test;

    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("[CPPUI DisplayList & Arena Test] Starting verification...");

    // 1. Verify LinearArena 8-byte alignment and sequential allocation
    // 1. 測試 LinearArena 8 字節對齊與分配
    rendering::LinearArena arena(1024);
    [[maybe_unused]] void* const p1 = arena.Allocate(3, 8);
    [[maybe_unused]] void* const p2 = arena.Allocate(5, 8);
    assert(reinterpret_cast<std::uintptr_t>(p1) % 8 == 0);
    assert(reinterpret_cast<std::uintptr_t>(p2) % 8 == 0);
    assert(static_cast<std::uint8_t*>(p2) >= static_cast<std::uint8_t*>(p1) + 3);
    compat::println("[PASS] LinearArena 8-byte alignment verification");

    // 2. Verify DrawingContext recording and DisplayList visitor traversal
    // 2. 測試 DrawingContext 錄製與 DisplayList 訪客遍歷
    rendering::DisplayList dl;
    rendering::DrawingContext dc(dl);

    dc.DrawRectangle(core::Rect(10, 10, 100, 50), core::Colors::Red);
    dc.PushClip(core::Rect(20, 20, 40, 40));
    dc.DrawRoundedRectangle(core::Rect(25, 25, 30, 30), 4.0f, core::Colors::Blue);
    dc.PopClip();
    dc.DrawLine(core::Point(0, 0), core::Point(50, 50), core::Colors::Green, 2.0f);

    assert(dl.GetOpCount() == 5);
    compat::println("[PASS] DrawingContext recorded 5 operations (total bytes: {})", dl.GetTotalBytes());

    std::size_t inspectedOps = 0;
    dl.ForEach([&]([[maybe_unused]] const rendering::DrawOpHeader& header, const void*) -> void {
        inspectedOps++;
        assert(header.size >= sizeof(rendering::DrawOpHeader));
    });
    assert(inspectedOps == 5);
    compat::println("[PASS] DisplayList ForEach traversal verified");

    // 3. Verify DisplayListRenderer clip stack and draw op dispatch
    // 3. 測試 DisplayListRenderer 剪裁與渲染分派
    rendering::SoftwareRenderTarget target;
    target.Resize(200, 200);
    target.Clear(core::Colors::Black);

    rendering::DisplayListRenderer renderer;
    [[maybe_unused]] const rendering::RenderStats stats = renderer.Render(dl, &target);
    assert(stats.totalOps == 5);
    // DrawRectangle, DrawRoundedRectangle, DrawLine
    assert(stats.renderedOps == 3);
    compat::println("[PASS] DisplayListRenderer executed rendering with clip stack");

    // 4. Verify O(1) end-of-frame Clear / Reset
    // 4. 測試幀末 O(1) 重設
    dl.Clear();
    assert(dl.IsEmpty());
    assert(dl.GetOpCount() == 0);
    assert(dl.GetTotalBytes() == 0);
    compat::println("[PASS] DisplayList O(1) Clear / Reset verified");

    // 5. Verify DrawText strict clipping within local clip bounds (zero outside pixel bleed)
    // 5. 測試 DrawText 與 DrawTextLayout 於局部剪裁區域之嚴格限制 (邊界外無像素污染)
    {
        rendering::DisplayList textDl;
        rendering::DrawingContext textDc(textDl);

        rendering::SoftwareRenderTarget textTarget;
        textTarget.Resize(200, 200);
        textTarget.Clear(core::Colors::Black);

        // Allow drawing only inside (50, 50, 100, 100)
        // 僅允許 (50, 50, 100, 100) 內部可繪製
        textDc.PushClip(core::Rect(50.0f, 50.0f, 100.0f, 100.0f));
        textDc.DrawText("ClippedTop", core::Point(10.0f, 10.0f), text::FontDescriptor("Arial", 14.0f), core::Colors::White);
        textDc.DrawText("ClippedBottom", core::Point(10.0f, 170.0f), text::FontDescriptor("Arial", 14.0f), core::Colors::White);
        textDc.DrawText("Inside", core::Point(60.0f, 60.0f), text::FontDescriptor("Arial", 14.0f), core::Colors::White);
        textDc.PopClip();

        rendering::DisplayListRenderer textRenderer;
        textRenderer.Render(textDl, &textTarget);

        const std::uint32_t* const pixels = textTarget.GetPixelBuffer();
        const std::uint32_t blackVal = core::Colors::Black.ToArgb();

        [[maybe_unused]] bool outsideUnmodified = true;
        for (std::int32_t y = 0; y < 50; ++y) {
            for (std::int32_t x = 0; x < 200; ++x) {
                if (pixels[static_cast<std::size_t>(y) * 200U + static_cast<std::size_t>(x)] != blackVal) {
                    outsideUnmodified = false;
                    break;
                }
            }
        }
        for (std::int32_t y = 150; y < 200; ++y) {
            for (std::int32_t x = 0; x < 200; ++x) {
                if (pixels[static_cast<std::size_t>(y) * 200U + static_cast<std::size_t>(x)] != blackVal) {
                    outsideUnmodified = false;
                    break;
                }
            }
        }
        assert(outsideUnmodified && "Pixels outside clip rect should not be modified by DrawText!");
        compat::println("[PASS] DrawText clip boundary clipping verified (no text bleed outside clip rect)");
    }

    // 6. Geometry degradation and pixel parity contract verification
    // 6. 幾何退化與像素一致性契約測試 (Geometry Degradation Parity Contract)
    {
        compat::println("[Test 6] Verifying geometry degradation and parity invariants...");
        constexpr std::uint32_t kSize = 100;

        rendering::DisplayList dlRect;
        rendering::DrawingContext dcRect(dlRect);
        dcRect.DrawRectangle(core::Rect(10.0f, 10.0f, 80.0f, 80.0f), core::Colors::Blue);

        rendering::DisplayList dlRoundRect;
        rendering::DrawingContext dcRoundRect(dlRoundRect);
        // Zero-radius rounded rect must unconditionally degrade to standard rect
        // 半徑為 0 之圓角矩形必須無條件退化為標準矩形
        dcRoundRect.DrawRoundedRectangle(core::Rect(10.0f, 10.0f, 80.0f, 80.0f), 0.0f, core::Colors::Blue);

        rendering::SoftwareRenderTarget targetRect;
        targetRect.Resize(kSize, kSize);
        targetRect.Clear(core::Colors::Black);

        rendering::SoftwareRenderTarget targetRoundRect;
        targetRoundRect.Resize(kSize, kSize);
        targetRoundRect.Clear(core::Colors::Black);

        renderer.Render(dlRect, &targetRect);
        renderer.Render(dlRoundRect, &targetRoundRect);

        const auto spanRect = targetRect.GetPixelSpan();
        const auto spanRound = targetRoundRect.GetPixelSpan();

        const auto parity = test::PixelParityTestUtils::VerifyParity(
            spanRect, spanRound, kSize, kSize, 100.0, 1.0
        );
        assert(parity.passed && "Zero-radius rounded rect must be bitwise identical to standard rectangle!");

        // Verify opacity culling contract (Opacity 0.0f must cull draw op)
        // 測試透明度裁切契約 (Opacity 0.0f 必須全數剔除)
        rendering::DisplayList dlCull;
        rendering::DrawingContext dcCull(dlCull);
        dcCull.PushOpacity(0.0f);
        dcCull.DrawRectangle(core::Rect(0.0f, 0.0f, 50.0f, 50.0f), core::Colors::Red);
        dcCull.PopOpacity();

        [[maybe_unused]] const rendering::RenderStats cullStats = renderer.Render(dlCull, &targetRect);
        assert(cullStats.culledOps == 1 && "Opacity 0.0f must cull the draw op!");
        compat::println(
            "[PASS] Geometry degradation and opacity cull contract verified (MSE={:.4f}, PSNR={:.1f} dB)",
            parity.mse,
            parity.psnr
        );
    }

    // 7. Recording benchmark: 50,000 geometry commands in a single frame
    // 7. 極限效能基準測試 (Benchmark): 單幀錄製 50,000 個幾何指令
    constexpr std::size_t BENCHMARK_OP_COUNT = 50000;
    compat::println("[BENCHMARK] Starting recording benchmark with {} operations...", BENCHMARK_OP_COUNT);

    const auto benchStart = std::chrono::high_resolution_clock::now();
    for (std::size_t i = 0; i < BENCHMARK_OP_COUNT; ++i) {
        const float fi = static_cast<float>(i % 100);
        dc.DrawRectangle(core::Rect(fi, fi, 20.0f, 20.0f), core::Colors::SteelBlue);
    }
    const auto benchEnd = std::chrono::high_resolution_clock::now();

    [[maybe_unused]] const double elapsedMs = std::chrono::duration<double, std::milli>(benchEnd - benchStart).count();
    compat::println("[BENCHMARK] 50,000 Ops recorded in {:.3f} ms (Target < 1.5 ms)", elapsedMs);
    compat::println(
        "[BENCHMARK] DisplayList total memory used: {:.2f} KB, Op Count: {}",
        static_cast<double>(dl.GetTotalBytes()) / 1024.0,
        dl.GetOpCount()
    );

    assert(dl.GetOpCount() == BENCHMARK_OP_COUNT);
    // Relaxed threshold to tolerate parallel CI load jitter (typically < 1.5 ms)
    // 寬鬆斷言防平行負載抖動，實測通常遠低於 1.5ms
    assert(elapsedMs < 50.0);

    dl.Clear();
    compat::println("[PASS] 50,000 Ops benchmark passed within thresholds!");

    // 8. Verify LinearArena page-chaining pointer stability across growth
    // 8. 驗證 LinearArena 分頁鏈結與擴容指標穩定性
    {
        rendering::LinearArena pagedArena(4096);
        auto* const anchor = static_cast<std::uint64_t*>(pagedArena.Allocate(sizeof(std::uint64_t), 8));
        *anchor = 0xDEADBEEFCAFEBABEULL;
        void* const page2Ptr = pagedArena.Allocate(8192, 16);
        assert(page2Ptr != nullptr);
        assert(reinterpret_cast<std::uintptr_t>(page2Ptr) % 16 == 0);
        assert(*anchor == 0xDEADBEEFCAFEBABEULL && "Page chaining must preserve earlier pointers");
        assert(pagedArena.GetPageCount() >= 2);
        pagedArena.Reset();
        assert(pagedArena.GetUsedBytes() == 0);
    }

    // 9. Verify DisplayList state machine (Idle -> Recording -> Sealed -> Reset) & DoubleBuffer
    // 9. 驗證 DisplayList 狀態機與無鎖雙緩衝交換
    {
        rendering::DisplayList stateDl;
        assert(stateDl.GetState() == rendering::DisplayListState::Idle);
        stateDl.BeginRecord();
        assert(stateDl.GetState() == rendering::DisplayListState::Recording);
        stateDl.PushOp(rendering::DrawOpType::DrawRectangle, rendering::DrawRectOp(core::Rect(0, 0, 10, 10), core::Colors::Red));
        stateDl.EndRecord();
        assert(stateDl.GetState() == rendering::DisplayListState::Sealed);

        bool caughtSealedWrite = false;
        try {
            stateDl.PushHeaderOnly(rendering::DrawOpType::PopClip);
        } catch (const std::logic_error&) {
            caughtSealedWrite = true;
        }
        assert(caughtSealedWrite && "Writing to a Sealed DisplayList must throw std::logic_error");

        stateDl.Reset();
        assert(stateDl.GetState() == rendering::DisplayListState::Idle);
        assert(stateDl.IsEmpty());

        rendering::DisplayListDoubleBuffer doubleBuf(4096);
        rendering::DisplayList& writeDl = doubleBuf.BeginWrite();
        rendering::DrawingContext writeDc(writeDl);
        writeDc.DrawText("DoubleBuffer Zero-Alloc Text", core::Point(5.0f, 5.0f), text::FontDescriptor("Segoe UI", 12.0f), core::Colors::White);
        const rendering::DisplayList& readDl = doubleBuf.EndWriteAndSwap();
        assert(readDl.IsSealed());
        assert(readDl.GetOpCount() == 1);
    }

    compat::println("[CPPUI DisplayList & Arena Test] All tests passed successfully!");
    return 0;
}
