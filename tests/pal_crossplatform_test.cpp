// filepath: tests/pal_crossplatform_test.cpp
/**
 * @file pal_crossplatform_test.cpp
 * @brief Unit tests for cross-platform generic PAL (PlatformWindowGeneric), event injection, software raster fallback, and defensive bounds.
 *        跨平台通用 PAL (PlatformWindowGeneric)、事件注入、軟體光柵備援與防禦性邊界單元測試。
 */

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"
#include "ui/pal/PlatformWindowGeneric.hpp"
#include "ui/rendering/backend/IRenderContext.hpp"
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#include "ui/text/FontManager.hpp"

/// <summary>
/// Entry point executing cross-platform generic PAL, text fallback, and rasterizer unit tests.
/// 測試進入點，執行跨平台通用 PAL、文字備援排版與軟體光柵化單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace pal = cppui::pal;
    namespace core = cppui::core;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Cross-Platform Generic PAL & Backend Test  ");
    compat::println("==========================================================");

    // 1. Test PlatformWindowFactory::CreateGeneric instantiation
    // 1. 測試 PlatformWindowFactory::CreateGeneric 實例化
    pal::WindowDesc desc;
    desc.title = "Generic PAL Test Window";
    desc.width = 640;
    desc.height = 480;

    auto window = pal::PlatformWindowFactory::CreateGeneric(desc);
    assert(window != nullptr);
    assert(!window->IsClosed());
    assert(window->GetSize().width == 640.0f);
    assert(window->GetSize().height == 480.0f);
    assert(window->GetDpiScale() == 1.0f);
    compat::println("[PASS] PlatformWindowFactory::CreateGeneric creation & dimensions");

    // 2. Test dynamic size and DPI adjustments
    // 2. 測試尺寸與 DPI 動態調整
    auto* const genericWin = dynamic_cast<pal::PlatformWindowGeneric*>(window.get());
    assert(genericWin != nullptr);

    [[maybe_unused]] bool resizeFired = false;
    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::WindowResize) {
            resizeFired = true;
            assert(e.window.width == 800);
            assert(e.window.height == 600);
        }
    });

    window->SetSize(800, 600);
    window->PollEvents();
    assert(resizeFired);
    assert(window->GetSize().width == 800.0f);
    assert(window->GetSize().height == 600.0f);
    compat::println("[PASS] SetSize & WindowResize event callback dispatch");

    // 3. Test event injection (InjectEvent) and polling (PollEvents)
    // 3. 測試事件注入 (InjectEvent) 與輪詢 (PollEvents)
    [[maybe_unused]] bool mouseFired = false;
    [[maybe_unused]] bool keyFired = false;

    window->SetEventCallback([&](const pal::RawInputEvent& e) -> void {
        if (e.type == pal::RawEventType::MouseDown) {
            mouseFired = true;
            assert(e.mouse.position.x == 120.0f);
            assert(e.mouse.position.y == 240.0f);
            assert(e.mouse.button == pal::RawMouseButton::Left);
        } else if (e.type == pal::RawEventType::KeyDown) {
            keyFired = true;
            assert(e.key.virtualKey == static_cast<std::uint32_t>(cppui::input::Key::A));
        }
    });

    const core::Point pt(120.0f, 240.0f);
    genericWin->InjectEvent(pal::RawInputEvent::MakeMouseDown(
        pt, pt, pal::RawMouseButton::Left, 1, pal::KeyModifiers::None, 100));
    genericWin->InjectEvent(pal::RawInputEvent::MakeKeyDown(
        cppui::input::Key::A, 0, pal::KeyModifiers::None, 110));

    window->PollEvents();
    assert(mouseFired);
    assert(keyFired);
    compat::println("[PASS] InjectEvent & PollEvents mouse and key dispatch");

    // 4. Test PresentFramebuffer and pixel buffer retention
    // 4. 測試 PresentFramebuffer 與像素寫入
    const std::vector<std::uint32_t> testPixels(800 * 600, 0xFF112233); // Test specific pixel value / 測試特定像素值
    window->PresentFramebuffer(testPixels.data(), 800, 600);

    [[maybe_unused]] const auto fbPixels = genericWin->GetFramebufferPixels();
    assert(fbPixels.size() == 800 * 600);
    assert(fbPixels[0] == 0xFF112233);
    assert(fbPixels[800 * 600 - 1] == 0xFF112233);
    compat::println("[PASS] PresentFramebuffer & GetFramebufferPixels pixel retention");

    // 5. Test pure C++ multiline text layout fallback and wrapping
    // 5. 測試純 C++ 多行文字排版備援與換行
    const text::FontDescriptor font("Segoe UI", 16.0f);
    const compat::string_view multilineText = "Hello\nWorld CPPUI Cross-Platform";
    const text::TextLayout layout = text::TextLayoutEngine::Get().CreateLayout(
        multilineText, font, 200.0f, 1000.0f,
        text::TextAlignment::Left, text::TextWrapping::WordWrap, text::TextTrimming::None
    );

    assert(layout.GetLineCount() >= 2);
    assert(layout.GetSize().height > 16.0f);
    compat::println("[PASS] Cross-platform multiline text layout calculation (LineCount: {})", layout.GetLineCount());

    // 6. Test hit-testing (HitTestPoint / HitTestTextPosition)
    // 6. 測試命中測試 (HitTestPoint / HitTestTextPosition)
    [[maybe_unused]] const text::TextHitTestResult hit = layout.HitTestPoint(core::Point(10.0f, 5.0f));
    assert(hit.cursorRect.width > 0.0f);
    assert(hit.cursorRect.height > 0.0f);

    [[maybe_unused]] const core::Rect cursor = layout.HitTestTextPosition(0);
    assert(cursor.width > 0.0f);
    assert(cursor.height > 0.0f);
    compat::println("[PASS] HitTestPoint & HitTestTextPosition fallback geometry");

    // 7. Test built-in pure C++ software font rasterizer (8x8 fallback rasterizer)
    // 7. 測試內建純 C++ 軟體字型光柵化器 (8x8 fallback rasterizer)
    rendering::SoftwareRenderTarget rt;
    rt.Resize(100, 50);
    rt.Clear(core::Colors::Black);

    rt.DrawText("ABC", core::Point(5, 5), "Default", 8.0f, 400, 0, core::Colors::White);
    const std::uint32_t* const buf = rt.GetPixelBuffer();
    [[maybe_unused]] bool foundWhitePixel = false;
    for (std::size_t i = 0; i < 100 * 50; ++i) {
        if ((buf[i] & 0x00FFFFFF) != 0) {
            foundWhitePixel = true;
            break;
        }
    }
    assert(foundWhitePixel);
    compat::println("[PASS] SoftwareRenderTarget 8x8 fallback font glyph rasterization");

    // 8. Window close lifecycle
    // 8. 視窗關閉生命週期
    window->Close();
    assert(window->IsClosed());
    compat::println("[PASS] PlatformWindowGeneric Close lifecycle");

    // 9. Test PlatformWindowFactory contract boundaries (Fail-Fast Checks)
    // 9. 測試 PlatformWindowFactory 契約邊界 (Fail-Fast Checks)
    [[maybe_unused]] bool zeroWidthCaught = false;
    try {
        pal::WindowDesc invalidDesc;
        invalidDesc.width = 0;
        invalidDesc.height = 100;
        [[maybe_unused]] auto unused = pal::PlatformWindowFactory::CreateGeneric(invalidDesc);
    } catch (const std::invalid_argument&) {
        zeroWidthCaught = true;
    }
    assert(zeroWidthCaught);

    [[maybe_unused]] bool zeroCreateCaught = false;
    try {
        pal::WindowDesc invalidDesc;
        invalidDesc.width = 0;
        invalidDesc.height = 0;
        [[maybe_unused]] auto unused = pal::PlatformWindowFactory::Create(invalidDesc);
    } catch (const std::invalid_argument&) {
        zeroCreateCaught = true;
    }
    assert(zeroCreateCaught);
    compat::println("[PASS] PlatformWindowFactory zero dimensions exception verified");

    compat::println("[CPPUI Test] All cross-platform generic PAL tests passed successfully!");
    return 0;
}
