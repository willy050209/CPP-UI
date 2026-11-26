// filepath: tests/pal_test.cpp
/**
 * @file pal_test.cpp
 * @brief Unit tests for Platform Abstraction Layer (PAL) raw input events, key modifiers, and software rasterization.
 *        平台抽象層 (PAL) 原始事件封裝、修飾鍵運算與軟體光柵化單元測試。
 */

#include <cassert>
#include <cstdint>
#include "compat/Compat.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"

/// <summary>
/// Entry point executing PAL raw event and software render target unit tests.
/// 測試進入點，執行 PAL 原始事件與軟體渲染目標單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace pal = cppui::pal;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;

    compat::println("[CPPUI PAL & Backend Test] Starting verification...");

    // 1. Test RawInputEvent modifier bitwise operations
    // 1. 測試 RawInputEvent 修飾鍵位元運算
    const pal::KeyModifiers mods = pal::KeyModifiers::Control | pal::KeyModifiers::Shift;
    assert(pal::HasModifier(mods, pal::KeyModifiers::Control));
    assert(pal::HasModifier(mods, pal::KeyModifiers::Shift));
    assert(!pal::HasModifier(mods, pal::KeyModifiers::Alt));
    compat::println("[PASS] KeyModifiers bitwise operations");

    // 2. Test RawInputEvent mouse event encapsulation (logical and physical coordinates)
    // 2. 測試 RawInputEvent 滑鼠事件封裝 (邏輯座標與物理座標)
    const core::Point logicalPt(100.0f, 200.0f);
    const core::Point physicalPt(150.0f, 300.0f); // Assume 150% DPI scaling / 假設 150% 縮放
    [[maybe_unused]] const pal::RawInputEvent mouseMove =
        pal::RawInputEvent::MakeMouseMove(logicalPt, physicalPt, mods, 1000);
    assert(mouseMove.type == pal::RawEventType::MouseMove);
    assert(mouseMove.mouse.position.x == 100.0f);
    assert(mouseMove.mouse.position.y == 200.0f);
    assert(mouseMove.mouse.physicalPosition.x == 150.0f);
    assert(mouseMove.mouse.physicalPosition.y == 300.0f);
    assert(mouseMove.timestampMs == 1000);
    compat::println("[PASS] RawInputEvent::MakeMouseMove (Logical & Physical Coordinates)");

    [[maybe_unused]] const pal::RawInputEvent mouseDown =
        pal::RawInputEvent::MakeMouseDown(logicalPt, physicalPt, pal::RawMouseButton::Left, 2, mods, 1050);
    assert(mouseDown.type == pal::RawEventType::MouseDown);
    assert(mouseDown.mouse.button == pal::RawMouseButton::Left);
    assert(mouseDown.mouse.physicalPosition.x == 150.0f);
    assert(mouseDown.mouse.clickCount == 2);
    compat::println("[PASS] RawInputEvent::MakeMouseDown (Double Click & Physical Pos)");

    // 3. Test SoftwareRenderTarget geometry rasterization and clear
    // 3. 測試 SoftwareRenderTarget 幾何光柵化與清屏
    rendering::SoftwareRenderTarget target;
    target.Resize(200, 100);
    assert(target.GetWidth() == 200);
    assert(target.GetHeight() == 100);

    // Clear target to blue
    // 清屏為藍色
    target.Clear(core::Colors::Blue);
    [[maybe_unused]] const std::uint32_t* const pixels = target.GetPixelBuffer();
    // Check blue channel of the first pixel (BGRA: B=255, G=0, R=0, A=255 -> 0xFFFF0000 or 0xFF0000FF)
    // 檢查第一個像素的藍色分量 (BGRA: B=255, G=0, R=0, A=255 -> 0xFFFF0000 或 0xFF0000FF)
    assert((pixels[0] & 0xFF) == 255);

    // Fill red rectangle
    // 填充紅色矩形
    const core::Rect fillRc(10, 10, 50, 50);
    target.FillRect(fillRc, core::Colors::Red);
    // Check pixel at (10, 10) is red (BGRA: R=255 -> 0x00FF0000)
    // 檢查 (10, 10) 像素是否為紅色 (BGRA: R=255 -> 0x00FF0000)
    [[maybe_unused]] const std::uint32_t redPixel = pixels[10 * 200 + 10];
    assert(((redPixel >> 16) & 0xFF) == 255);
    compat::println("[PASS] SoftwareRenderTarget Clear & FillRect");

    compat::println("[CPPUI PAL & Backend Test] All tests passed successfully!");
    return 0;
}
