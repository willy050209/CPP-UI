// filepath: tests/pal_x11_test.cpp
/**
 * @file pal_x11_test.cpp
 * @brief Unit tests for the Linux X11 native window backend (PlatformWindowX11) lifecycle, rendering, and contract bounds.
 *        Linux X11 實體視窗後端 (PlatformWindowX11) 生命週期、繪製與契約邊界單元測試。
 */

#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/pal/IPlatformWindow.hpp"
#include "ui/pal/PlatformWindowFactory.hpp"

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
#include "../src/pal/x11/PlatformWindowX11.hpp"
#endif

/// <summary>
/// Entry point executing X11 platform window lifecycle and fail-fast contract tests.
/// 測試進入點，執行 X11 平台視窗生命週期與 Fail-Fast 契約邊界測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace pal = cppui::pal;

    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Linux X11 Native Window (PlatformWindowX11) ");
    compat::println("==========================================================");

    // 1. Test parameter contract boundary guards (Fail-Fast: zero width/height must throw std::invalid_argument)
    // 1. 測試參數契約邊界防護 (Fail-Fast: 寬高為 0 必須擲出 std::invalid_argument)
    [[maybe_unused]] bool zeroWidthCaught = false;
    try {
        pal::WindowDesc invalidDesc;
        invalidDesc.width = 0;
        invalidDesc.height = 400;
        [[maybe_unused]] auto unused = pal::PlatformWindowFactory::CreateX11(invalidDesc);
    } catch (const std::invalid_argument&) {
        zeroWidthCaught = true;
    }
    assert(zeroWidthCaught);
    compat::println("[PASS] Fail-fast: zero width caught via std::invalid_argument");

    [[maybe_unused]] bool zeroHeightCaught = false;
    try {
        pal::WindowDesc invalidDesc;
        invalidDesc.width = 600;
        invalidDesc.height = 0;
        [[maybe_unused]] auto unused = pal::PlatformWindowFactory::CreateX11(invalidDesc);
    } catch (const std::invalid_argument&) {
        zeroHeightCaught = true;
    }
    assert(zeroHeightCaught);
    compat::println("[PASS] Fail-fast: zero height caught via std::invalid_argument");

#if defined(CPPUI_HAS_X11) && CPPUI_HAS_X11
    const char* const displayEnv = std::getenv("DISPLAY");
    if (displayEnv && displayEnv[0] != '\0') {
        compat::println("[INFO] DISPLAY is set to: ", displayEnv, ", testing live X11 window...");

        // 2. Test creating a native X11 window
        // 2. 測試建立 X11 實體視窗
        pal::WindowDesc desc;
        desc.title = "CPPUI X11 PAL Unit Test";
        desc.width = 640;
        desc.height = 480;
        desc.visible = false; // Run invisibly during tests to avoid screen interference / 測試階段以不可見方式執行，避免干擾畫面

        auto window = pal::PlatformWindowFactory::CreateX11(desc);
        assert(window != nullptr);
        assert(!window->IsClosed());
        assert(window->GetSize().width == 640.0f);
        assert(window->GetSize().height == 480.0f);
        assert(window->GetDpiScale() >= 1.0f);
        assert(window->GetNativeHandle() != nullptr);
        compat::println("[PASS] PlatformWindowX11 creation, dimensions & NativeHandle");

        // 3. Test dynamic window resizing and title update
        // 3. 測試動態調整視窗尺寸與標題
        window->SetSize(800, 600);
        assert(window->GetSize().width == 800.0f);
        assert(window->GetSize().height == 600.0f);

        window->SetTitle("CPPUI X11 Unit Test - Resized");
        compat::println("[PASS] PlatformWindowX11 SetSize & SetTitle");

        // 4. Test double-buffered pixel presentation (PresentFramebuffer)
        // 4. 測試雙緩衝像素繪製 (PresentFramebuffer)
        const std::vector<std::uint32_t> testPixels(800 * 600, 0xFF336699);
        window->PresentFramebuffer(testPixels, 800, 600);
        compat::println("[PASS] PlatformWindowX11 PresentFramebuffer 800x600");

        // 5. Test event polling and wake-up mechanism
        // 5. 測試事件輪詢與喚醒機制
        window->WakeUp();
        window->PollEvents();
        compat::println("[PASS] PlatformWindowX11 WakeUp & PollEvents");

        // 6. Test window close lifecycle
        // 6. 測試視窗關閉生命週期
        window->Close();
        assert(window->IsClosed());
        compat::println("[PASS] PlatformWindowX11 Close lifecycle");

        // 7. Test factory auto-detection: Create should succeed when DISPLAY is set
        // 7. 測試工廠自動決策：具備 DISPLAY 時 PlatformWindowFactory::Create 應成功返回
        auto autoWindow = pal::PlatformWindowFactory::Create(desc);
        assert(autoWindow != nullptr);
        assert(!autoWindow->IsClosed());
        autoWindow->Close();
        compat::println("[PASS] PlatformWindowFactory::Create auto-detection with DISPLAY");
    } else {
        compat::println("[INFO] DISPLAY is not set. Testing fallback to std::runtime_error for CreateX11...");
        [[maybe_unused]] bool runtimeErrorCaught = false;
        try {
            pal::WindowDesc desc;
            desc.width = 400;
            desc.height = 300;
            [[maybe_unused]] auto unused = pal::PlatformWindowFactory::CreateX11(desc);
        } catch (const std::runtime_error&) {
            runtimeErrorCaught = true;
        }
        assert(runtimeErrorCaught);
        compat::println("[PASS] PlatformWindowFactory::CreateX11 threw std::runtime_error without DISPLAY");
    }
#else
    compat::println("[INFO] CPPUI_HAS_X11 is not defined in this build.");
#endif

    compat::println("All X11 Platform Window unit tests passed successfully!");
    return 0;
}
