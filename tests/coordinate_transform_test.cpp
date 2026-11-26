// filepath: tests/coordinate_transform_test.cpp
/**
 * @file coordinate_transform_test.cpp
 * @brief Unit tests for high-DPI physical/logical bidirectional coordinate transformation and safety guards.
 *        高 DPI 物理座標與邏輯座標雙向轉換及防禦機制單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/core/CoordinateTransform.hpp"
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace {

/// <summary>
/// Compares two floats for approximate equality within epsilon.
/// 比較兩個浮點數是否在容差範圍內近似相等。
/// </summary>
COMPAT_NODISCARD inline auto ApproxEqual(const float a, const float b, const float eps = 1e-4f) noexcept -> bool {
    return std::fabs(a - b) <= eps;
}

/// <summary>
/// Compares two Point values for approximate equality.
/// 比較兩個 Point 座標是否在容差範圍內近似相等。
/// </summary>
COMPAT_NODISCARD inline auto ApproxEqual(const cppui::core::Point a, const cppui::core::Point b, const float eps = 1e-4f) noexcept -> bool {
    return ApproxEqual(a.x, b.x, eps) && ApproxEqual(a.y, b.y, eps);
}

/// <summary>
/// Compares two Size values for approximate equality.
/// 比較兩個 Size 尺寸是否在容差範圍內近似相等。
/// </summary>
COMPAT_NODISCARD inline auto ApproxEqual(const cppui::core::Size a, const cppui::core::Size b, const float eps = 1e-4f) noexcept -> bool {
    return ApproxEqual(a.width, b.width, eps) && ApproxEqual(a.height, b.height, eps);
}

/// <summary>
/// Compares two Rect values for approximate equality.
/// 比較兩個 Rect 矩形是否在容差範圍內近似相等。
/// </summary>
COMPAT_NODISCARD inline auto ApproxEqual(const cppui::core::Rect a, const cppui::core::Rect b, const float eps = 1e-4f) noexcept -> bool {
    return ApproxEqual(a.x, b.x, eps) && ApproxEqual(a.y, b.y, eps) &&
           ApproxEqual(a.width, b.width, eps) && ApproxEqual(a.height, b.height, eps);
}

/// <summary>
/// Compares two Thickness values for approximate equality.
/// 比較兩個 Thickness 邊距是否在容差範圍內近似相等。
/// </summary>
COMPAT_NODISCARD inline auto ApproxEqual(const cppui::core::Thickness a, const cppui::core::Thickness b, const float eps = 1e-4f) noexcept -> bool {
    return ApproxEqual(a.left, b.left, eps) && ApproxEqual(a.top, b.top, eps) &&
           ApproxEqual(a.right, b.right, eps) && ApproxEqual(a.bottom, b.bottom, eps);
}

} // anonymous namespace

int main() {
    namespace core = cppui::core;

    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI] CoordinateTransform Verification Tests ");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // [Test 1] Construction & DPI Scale Mutation
    // [測試 1] 建構與 DPI 縮放比例變更
    // -------------------------------------------------------------------------
    compat::println("[Test 1] Construction & DPI Scale Mutation...");
    {
        core::CoordinateTransform ctDefault;
        assert(ApproxEqual(ctDefault.GetDpiScale(), 1.0f));

        const core::CoordinateTransform ct150(1.5f);
        assert(ApproxEqual(ct150.GetDpiScale(), 1.5f));

        ctDefault.SetDpiScale(2.0f);
        assert(ApproxEqual(ctDefault.GetDpiScale(), 2.0f));

        compat::println("  [PASS] Default scale and setter verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 2] 100% DPI (1.0x) Identity Transformation
    // [測試 2] 100% DPI (1.0x) 恆等轉換
    // -------------------------------------------------------------------------
    compat::println("[Test 2] 100% DPI (1.0x) Identity Transformation...");
    {
        const core::CoordinateTransform ct(1.0f);

        const core::Point pt(120.0f, 450.0f);
        assert(ApproxEqual(ct.ToLogical(pt), pt));
        assert(ApproxEqual(ct.ToPhysical(pt), pt));

        const core::Size sz(800.0f, 600.0f);
        assert(ApproxEqual(ct.ToLogical(sz), sz));
        assert(ApproxEqual(ct.ToPhysical(sz), sz));

        const core::Rect rc(10.0f, 20.0f, 300.0f, 400.0f);
        assert(ApproxEqual(ct.ToLogical(rc), rc));
        assert(ApproxEqual(ct.ToPhysical(rc), rc));

        const core::Thickness th(5.0f, 10.0f, 15.0f, 20.0f);
        assert(ApproxEqual(ct.ToLogical(th), th));
        assert(ApproxEqual(ct.ToPhysical(th), th));

        [[maybe_unused]] const float val = 42.0f;
        assert(ApproxEqual(ct.ToLogical(val), val));
        assert(ApproxEqual(ct.ToPhysical(val), val));

        compat::println("  [PASS] 1.0x identity conversion preserved 1:1.");
    }

    // -------------------------------------------------------------------------
    // [Test 3] High-DPI Scaling (1.25x, 1.5x, 2.0x, 3.0x)
    // [測試 3] 高 DPI 縮放轉換精度 (1.25x, 1.5x, 2.0x)
    // -------------------------------------------------------------------------
    compat::println("[Test 3] High-DPI Scaling Precision...");
    {
        // Typical 150% DPI scenario: physical button (36, 120) -> logical (24, 80)
        // 150% DPI 典型情境：視窗按鈕物理 (36, 120) -> 邏輯 (24, 80)
        const core::CoordinateTransform ct150(1.5f);

        const core::Point physicalBtn(36.0f, 120.0f);
        const core::Point logicalBtn = ct150.ToLogical(physicalBtn);
        assert(ApproxEqual(logicalBtn, core::Point(24.0f, 80.0f)));

        [[maybe_unused]] const core::Point backPhysical = ct150.ToPhysical(logicalBtn);
        assert(ApproxEqual(backPhysical, physicalBtn));

        const core::Size physicalSize(150.0f, 300.0f);
        assert(ApproxEqual(ct150.ToLogical(physicalSize), core::Size(100.0f, 200.0f)));
        assert(ApproxEqual(ct150.ToPhysical(core::Size(100.0f, 200.0f)), physicalSize));

        const core::Rect physicalRect(15.0f, 30.0f, 150.0f, 75.0f);
        assert(ApproxEqual(ct150.ToLogical(physicalRect), core::Rect(10.0f, 20.0f, 100.0f, 50.0f)));

        const core::Thickness physicalMargin(15.0f, 30.0f, 45.0f, 60.0f);
        assert(ApproxEqual(ct150.ToLogical(physicalMargin), core::Thickness(10.0f, 20.0f, 30.0f, 40.0f)));

        // 200% DPI (2.0x) scenario
        // 200% DPI (2.0x) 情境
        const core::CoordinateTransform ct200(2.0f);
        assert(ApproxEqual(ct200.ToLogical(core::Point(200.0f, 100.0f)), core::Point(100.0f, 50.0f)));
        assert(ApproxEqual(ct200.ToPhysical(core::Point(100.0f, 50.0f)), core::Point(200.0f, 100.0f)));

        // 125% DPI (1.25x) scenario
        // 125% DPI (1.25x) 情境
        const core::CoordinateTransform ct125(1.25f);
        assert(ApproxEqual(ct125.ToLogical(core::Point(125.0f, 250.0f)), core::Point(100.0f, 200.0f)));
        assert(ApproxEqual(ct125.ToPhysical(core::Point(100.0f, 200.0f)), core::Point(125.0f, 250.0f)));

        compat::println("  [PASS] High-DPI (1.25x, 1.5x, 2.0x) conversions accurate.");
    }

    // -------------------------------------------------------------------------
    // [Test 4] Static Helper Functions
    // [測試 4] 無狀態靜態輔助函數
    // -------------------------------------------------------------------------
    compat::println("[Test 4] Static Helper Functions...");
    {
        [[maybe_unused]] const core::Point pPhys = core::CoordinateTransform::LogicalToPhysical(core::Point(20.0f, 30.0f), 1.5f);
        assert(ApproxEqual(pPhys, core::Point(30.0f, 45.0f)));

        [[maybe_unused]] const core::Point pLog = core::CoordinateTransform::PhysicalToLogical(core::Point(30.0f, 45.0f), 1.5f);
        assert(ApproxEqual(pLog, core::Point(20.0f, 30.0f)));

        [[maybe_unused]] const core::Size sPhys = core::CoordinateTransform::LogicalToPhysical(core::Size(40.0f, 60.0f), 2.0f);
        assert(ApproxEqual(sPhys, core::Size(80.0f, 120.0f)));

        [[maybe_unused]] const core::Size sLog = core::CoordinateTransform::PhysicalToLogical(core::Size(80.0f, 120.0f), 2.0f);
        assert(ApproxEqual(sLog, core::Size(40.0f, 60.0f)));

        [[maybe_unused]] const core::Rect rPhys = core::CoordinateTransform::LogicalToPhysical(core::Rect(10.0f, 20.0f, 50.0f, 60.0f), 1.5f);
        assert(ApproxEqual(rPhys, core::Rect(15.0f, 30.0f, 75.0f, 90.0f)));

        [[maybe_unused]] const core::Thickness tPhys = core::CoordinateTransform::LogicalToPhysical(core::Thickness(2.0f, 4.0f, 6.0f, 8.0f), 2.5f);
        assert(ApproxEqual(tPhys, core::Thickness(5.0f, 10.0f, 15.0f, 20.0f)));

        [[maybe_unused]] const float fLog = core::CoordinateTransform::PhysicalToLogical(150.0f, 1.5f);
        assert(ApproxEqual(fLog, 100.0f));

        [[maybe_unused]] const float fPhys = core::CoordinateTransform::LogicalToPhysical(100.0f, 1.5f);
        assert(ApproxEqual(fPhys, 150.0f));

        compat::println("  [PASS] Stateless static helper functions verified.");
    }

    // -------------------------------------------------------------------------
    // [Test 5] Round-Trip Conversion Invariant
    // [測試 5] 雙向往返轉換不變量
    // -------------------------------------------------------------------------
    compat::println("[Test 5] Round-Trip Conversion Invariant...");
    {
        const float testScales[] = { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f };
        for (const float scale : testScales) {
            const core::CoordinateTransform ct(scale);

            const core::Point ptOrig(123.45f, 678.91f);
            [[maybe_unused]] const core::Point ptRoundTrip = ct.ToPhysical(ct.ToLogical(ptOrig));
            assert(ApproxEqual(ptRoundTrip, ptOrig, 1e-3f));

            const core::Rect rcOrig(12.3f, 45.6f, 78.9f, 101.1f);
            [[maybe_unused]] const core::Rect rcRoundTrip = ct.ToPhysical(ct.ToLogical(rcOrig));
            assert(ApproxEqual(rcRoundTrip, rcOrig, 1e-3f));
        }

        compat::println("  [PASS] Round-trip identity invariant holds across all scales.");
    }

    // -------------------------------------------------------------------------
    // [Test 6] Safety Guard against Non-positive Scales
    // [測試 6] 非正數縮放比例安全防禦
    // -------------------------------------------------------------------------
    compat::println("[Test 6] Safety Guard against Non-positive Scales...");
    {
        // scale <= 0.0f must fall back to 1.0f to prevent division by zero
        // scale <= 0.0f 應自動回退為 1.0f，防止浮點除零崩潰
        const core::CoordinateTransform ctZero(0.0f);
        assert(ApproxEqual(ctZero.GetDpiScale(), 1.0f));

        const core::CoordinateTransform ctNeg(-1.5f);
        assert(ApproxEqual(ctNeg.GetDpiScale(), 1.0f));

        core::CoordinateTransform ctSetter;
        ctSetter.SetDpiScale(0.0f);
        assert(ApproxEqual(ctSetter.GetDpiScale(), 1.0f));
        ctSetter.SetDpiScale(-5.0f);
        assert(ApproxEqual(ctSetter.GetDpiScale(), 1.0f));

        // Static helper fallback on non-positive scale
        // 靜態方法非正數縮放回退
        [[maybe_unused]] const core::Point ptFallback = core::CoordinateTransform::PhysicalToLogical(core::Point(100.0f, 200.0f), 0.0f);
        assert(ApproxEqual(ptFallback, core::Point(100.0f, 200.0f)));

        compat::println("  [PASS] Division by zero prevented with fallback to 1.0f.");
    }

    compat::println("=================================================");
    compat::println(" ALL COORDINATE TRANSFORM TESTS PASSED!          ");
    compat::println("=================================================");
    return 0;
}
