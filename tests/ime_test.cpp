// filepath: tests/ime_test.cpp
/**
 * @file ime_test.cpp
 * @brief Unit tests for Input Method Editor (IME) deep integration, composition pipeline, candidate window positioning, and TextBox interaction.
 *        文字輸入法 (IME) 深度整合、組字管線、候選字窗定位與 TextBox 互動單元測試。
 */

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/pal/RawInputEvent.hpp"
#include "ui/input/KeyEventArgs.hpp"
#include "ui/input/RoutedEvent.hpp"
#include "ui/input/InputManager.hpp"
#include "ui/input/FocusManager.hpp"
#include "ui/controls/TextBox.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/app/Form.hpp"
#include "ui/rendering/DisplayList.hpp"
#include "ui/rendering/DrawingContext.hpp"
#include "ui/rendering/DisplayListRenderer.hpp"
#include "ui/text/TextLayoutEngine.hpp"
#if __has_include("ui/rendering/backend/SoftwareRenderContext.hpp")
#include "ui/rendering/backend/SoftwareRenderContext.hpp"
#else
#include "../src/rendering/backend/SoftwareRenderContext.hpp"
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <crtdbg.h>
#ifdef DrawText
#undef DrawText
#endif
#endif

namespace {

/// <summary>
/// Test 1: Verifies RawInputEvent IME fields and factory constructors.
/// 測試 1: 原始輸入事件 (RawInputEvent) 之 IME 欄位與工廠建構驗證。
/// </summary>
static auto TestRawImeEventFactories() -> void {
    namespace pal = cppui::pal;

    // Composition in-progress event
    // 組合中事件
    [[maybe_unused]] const pal::RawInputEvent compEvt =
        pal::RawInputEvent::MakeImeComposition("注音", 2, false, 12345);
    assert(compEvt.type == pal::RawEventType::ImeComposition);
    assert(compEvt.timestampMs == 12345);
    assert(std::string(compEvt.ime.text) == "注音");
    assert(compEvt.ime.cursorPosition == 2);
    assert(!compEvt.ime.isResult);

    // Composition committed result event
    // 定稿確認事件
    [[maybe_unused]] const pal::RawInputEvent commitEvt =
        pal::RawInputEvent::MakeImeComposition("確認字元", 0, true, 12346);
    assert(commitEvt.type == pal::RawEventType::ImeComposition);
    assert(commitEvt.timestampMs == 12346);
    assert(std::string(commitEvt.ime.text) == "確認字元");
    assert(commitEvt.ime.cursorPosition == 0);
    assert(commitEvt.ime.isResult);

    // End composition event
    // 結束組字事件
    [[maybe_unused]] const pal::RawInputEvent endEvt =
        pal::RawInputEvent::MakeImeEndComposition(12347);
    assert(endEvt.type == pal::RawEventType::ImeEndComposition);
    assert(endEvt.timestampMs == 12347);

    compat::println("[PASS] TestRawImeEventFactories passed.");
    std::fflush(stdout);
}

/// <summary>
/// Test 2: Verifies ImeCompositionEventArgs routed event argument encapsulation.
/// 測試 2: ImeCompositionEventArgs 路由事件參數封裝驗證。
/// </summary>
static auto TestImeCompositionEventArgs() -> void {
    namespace controls = cppui::controls;
    namespace input = cppui::input;

    controls::TextBox tb;
    [[maybe_unused]] const input::ImeCompositionEventArgs compArgs(
        input::StandardEvents::ImeComposition,
        &tb,
        "測試組字",
        3,
        false
    );

    assert(compArgs.GetCompositionText() == "測試組字");
    assert(compArgs.GetCursorPosition() == 3);
    assert(!compArgs.IsCommitted());
    assert(compArgs.GetSource() == &tb);

    [[maybe_unused]] const input::ImeCompositionEventArgs commitArgs(
        input::StandardEvents::ImeComposition,
        &tb,
        "定稿文字",
        0,
        true
    );
    assert(commitArgs.GetCompositionText() == "定稿文字");
    assert(commitArgs.GetCursorPosition() == 0);
    assert(commitArgs.IsCommitted());

    compat::println("[PASS] TestImeCompositionEventArgs passed.");
    std::fflush(stdout);
}

/// <summary>
/// Test 3: Verifies InputManager dispatch of IME events to the focused control.
/// 測試 3: InputManager 對焦點控制項之 IME 事件派發驗證。
/// </summary>
static auto TestInputManagerImeDispatch() -> void {
    namespace controls = cppui::controls;
    namespace input = cppui::input;
    namespace layout = cppui::layout;
    namespace pal = cppui::pal;

    const auto panel = std::make_shared<layout::StackPanel>();
    const auto tb = std::make_shared<controls::TextBox>();
    panel->AddChild(tb);

    // Focus the control
    // 元件獲焦
    input::FocusManager::Get().SetFocus(tb.get());
    assert(input::FocusManager::Get().GetFocusedElement() == tb.get());

    // Inject composition event
    // 注入組字事件
    const pal::RawInputEvent compEvt = pal::RawInputEvent::MakeImeComposition("ㄍ", 1, false);
    input::InputManager::Get().ProcessRawEvent(*panel, compEvt);
    assert(tb->GetCompositionText() == "ㄍ");
    assert(tb->GetCompositionCursor() == 1);
    assert(tb->GetText().empty()); // Main text not yet committed / 本文尚未變更

    // Inject commit result event
    // 注入定字確認事件
    const pal::RawInputEvent commitEvt = pal::RawInputEvent::MakeImeComposition("個", 0, true);
    input::InputManager::Get().ProcessRawEvent(*panel, commitEvt);
    assert(tb->GetCompositionText().empty()); // Composition buffer cleared / 組字暫存已清空
    assert(tb->GetText() == "個");            // Committed text updated / 內容已確認

    compat::println("[PASS] TestInputManagerImeDispatch passed.");
    std::fflush(stdout);
}

/// <summary>
/// Test 4: Verifies TextBox composition lifecycle, continuous commit, caret bounds, and layout measurement.
/// 測試 4: TextBox 組字流程、連續組字定稿、游標邊界與排版測量驗證。
/// </summary>
static auto TestTextBoxCompositionLifecycle() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;

    controls::TextBox tb;
    tb.SetText("ABC");
    tb.SetCaretIndex(3);

    // Verify initial caret bounds
    // 初始游標邊界檢驗
    [[maybe_unused]] const core::Rect caret1 = tb.GetCaretRect();
    assert(caret1.width > 0.0f);
    assert(caret1.height > 0.0f);

    // Inject composition string "DE"
    // 注入組字串 "DE"
    input::ImeCompositionEventArgs compArgs(
        input::StandardEvents::ImeComposition,
        &tb,
        "DE",
        2,
        false
    );
    tb.RaiseEvent(compArgs);
    assert(tb.GetCompositionText() == "DE");
    assert(tb.GetCompositionCursor() == 2);
    assert(tb.GetText() == "ABC"); // Text not committed yet / 內容未提交

    // Verify layout measurement during composition (desired width includes composition text)
    // 組字中排版測量檢驗 (期望尺寸應包含組字串寬度)
    [[maybe_unused]] const core::Size initialSize = tb.MeasureOverride(core::Size(1000.0f, 1000.0f));
    assert(initialSize.width > 0.0f);

    // Verify composition caret bounds (caret positioned after ABC + DE)
    // 組字游標邊界檢驗 (游標應位於 ABC + DE 之後)
    [[maybe_unused]] const core::Rect caret2 = tb.GetCaretRect();
    assert(caret2.x > caret1.x);

    // Commit "DE"
    // 確認提交 "DE"
    input::ImeCompositionEventArgs commitArgs(
        input::StandardEvents::ImeComposition,
        &tb,
        "DE",
        0,
        true
    );
    tb.RaiseEvent(commitArgs);
    assert(tb.GetCompositionText().empty());
    assert(tb.GetText() == "ABCDE");
    assert(tb.GetCaretIndex() == 5);

    compat::println("[PASS] TestTextBoxCompositionLifecycle passed.");
    std::fflush(stdout);
}

/// <summary>
/// Test 5: Verifies IME edge cases including ReadOnly protection, Clear reset, and LostFocus cleanup.
/// 測試 5: 邊界情況測試 (唯讀防護、清空重置、失焦清空)。
/// </summary>
static auto TestTextBoxImeEdgeCases() -> void {
    namespace controls = cppui::controls;
    namespace input = cppui::input;

    controls::TextBox tb;
    tb.SetText("ReadOnly");
    tb.SetReadOnly(true);

    // Composition and commits must be rejected in ReadOnly mode
    // 唯讀模式下組字與定稿應被拒絕
    input::ImeCompositionEventArgs compArgs(
        input::StandardEvents::ImeComposition,
        &tb,
        "嘗試輸入",
        0,
        false
    );
    tb.RaiseEvent(compArgs);
    assert(tb.GetCompositionText().empty());
    assert(tb.GetText() == "ReadOnly");

    // Disable ReadOnly and test LostFocus cleanup
    // 解除唯讀並測試失焦清空
    tb.SetReadOnly(false);
    input::ImeCompositionEventArgs compArgs2(
        input::StandardEvents::ImeComposition,
        &tb,
        "未確認組字",
        1,
        false
    );
    tb.RaiseEvent(compArgs2);
    assert(tb.GetCompositionText() == "未確認組字");

    // Simulate LostFocus
    // 模擬失焦
    input::FocusEventArgs lostFocusArgs(input::StandardEvents::LostFocus, &tb, &tb, nullptr);
    tb.RaiseEvent(lostFocusArgs);
    assert(tb.GetCompositionText().empty());

    // Test Clear() reset
    // 測試 Clear() 重置
    input::ImeCompositionEventArgs compArgs3(
        input::StandardEvents::ImeComposition,
        &tb,
        "殘留組字",
        2,
        false
    );
    tb.RaiseEvent(compArgs3);
    assert(tb.GetCompositionText() == "殘留組字");

    tb.Clear();
    assert(tb.GetCompositionText().empty());
    assert(tb.GetText().empty());
    assert(tb.GetCaretIndex() == 0);

    compat::println("[PASS] TestTextBoxImeEdgeCases passed.");
    std::fflush(stdout);
}

/// <summary>
/// Test 6: Verifies TextBox Chinese IME composition rendering and DisplayList UAF lifetime safety.
/// 測試 6: TextBox 中文 IME 組字渲染與 DisplayList 記憶體生命週期 UAF 防禦驗證。
/// </summary>
static auto TestTextBoxCompositionRenderingWithDisplayList() -> void {
    namespace controls = cppui::controls;
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace rendering = cppui::rendering;
    namespace text = cppui::text;

    // -------------------------------------------------------------------------
    // Test A: Verify DisplayList retains lifetime of temporary TextLayout (Defense Layer 1)
    // 測試 A: 驗證 DisplayList 對臨時排版物件之生命週期持有 (防禦層 1)
    // -------------------------------------------------------------------------
    {
        rendering::DisplayList tempDl;
        const text::FontDescriptor font("Microsoft JhengHei", 14.0f);

        {
            rendering::DrawingContext tempDc(tempDl);
            const text::TextLayout temporaryLayout =
                text::TextLayoutEngine::Get().CreateLayout("臨時排版物件", font, 1000.0f);
            assert(temporaryLayout.GetLineCount() > 0);
            tempDc.DrawTextLayout(temporaryLayout, core::Point(10.0f, 10.0f), core::Colors::White);
            // Exiting scope destroys temporaryLayout and tempDc
            // 離開此作用域區塊，temporaryLayout 與 tempDc 均解構
        }

        // Original TextLayout is destroyed; verify DisplayList preserves an internal copy to prevent UAF
        // 原始 TextLayout 已被解構，驗證 DisplayList 內部保留複本以防護 UAF
        rendering::SoftwareRenderTarget tempTarget;
        tempTarget.Resize(200, 100);
        rendering::DisplayListRenderer tempRenderer;
        [[maybe_unused]] const rendering::RenderStats tempStats = tempRenderer.Render(tempDl, &tempTarget);

        assert(tempStats.renderedOps > 0);
        assert(tempDl.GetOpCount() > 0);
    }

    // -------------------------------------------------------------------------
    // Test B: Verify full render loop of TextBox during Chinese IME composition (Defense Layer 2)
    // 測試 B: 驗證 TextBox 在中文 IME 組字狀態下的完整渲染迴圈 (防禦層 2)
    // -------------------------------------------------------------------------
    {
        controls::TextBox tb;
        tb.SetText("測試前置");
        // In UTF-8, "測試前置" uses 3 bytes per char; first 2 chars take 6 bytes
        // "測試前置" 在 UTF-8 中每字 3 位元組，前 2 字佔 6 位元組
        tb.SetCaretIndex(6);
        assert(tb.GetCaretIndex() == 6);

        // Inject uncommitted composition event ("中文組字中")
        // 注入未提交之組字事件 ("中文組字中")
        input::ImeCompositionEventArgs compArgs(
            input::StandardEvents::ImeComposition,
            &tb,
            "中文組字中",
            2,
            false
        );
        tb.RaiseEvent(compArgs);
        assert(tb.GetCompositionText() == "中文組字中");
        assert(tb.GetCompositionCursor() == 2);
        assert(tb.GetText() == "測試前置");

        // Configure control render bounds
        // 設定控制項渲染邊界
        tb.SetRenderBounds(core::Rect(0.0f, 0.0f, 300.0f, 40.0f));

        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);

        tb.Render(dc);
        assert(dl.GetOpCount() > 0);

        rendering::SoftwareRenderTarget target;
        target.Resize(300, 100);
        rendering::DisplayListRenderer renderer;
        [[maybe_unused]] const rendering::RenderStats stats = renderer.Render(dl, &target);

        assert(stats.renderedOps > 0);

        // ---------------------------------------------------------------------
        // Test C: Simulate multi-frame continuous composition updates and commit
        // 測試 C: 模擬多訊框連續組字更新與確認
        // ---------------------------------------------------------------------
        // Frame 1: Continuously update composition string to "中文組字更新"
        // 訊框 1: 連續變更組字字串為 "中文組字更新"
        dl.Clear();
        assert(dl.IsEmpty());

        input::ImeCompositionEventArgs updateArgs(
            input::StandardEvents::ImeComposition,
            &tb,
            "中文組字更新",
            4,
            false
        );
        tb.RaiseEvent(updateArgs);
        assert(tb.GetCompositionText() == "中文組字更新");
        assert(tb.GetCompositionCursor() == 4);

        tb.Render(dc);
        assert(dl.GetOpCount() > 0);

        [[maybe_unused]] const rendering::RenderStats updateStats = renderer.Render(dl, &target);
        assert(updateStats.renderedOps > 0);

        // Frame 2: Inject committed string event ("確認字串", committed = true)
        // 訊框 2: 注入定稿事件 ("確認字串", committed = true)
        dl.Clear();
        assert(dl.IsEmpty());

        input::ImeCompositionEventArgs commitArgs(
            input::StandardEvents::ImeComposition,
            &tb,
            "確認字串",
            0,
            true
        );
        tb.RaiseEvent(commitArgs);
        assert(tb.GetCompositionText().empty());
        assert(!tb.GetText().empty());
        assert(tb.GetText() == "測試確認字串前置");

        tb.Render(dc);
        assert(dl.GetOpCount() > 0);

        [[maybe_unused]] const rendering::RenderStats commitStats = renderer.Render(dl, &target);
        assert(commitStats.renderedOps > 0);
    }

    compat::println("[PASS] TestTextBoxCompositionRenderingWithDisplayList passed.");
    std::fflush(stdout);
}

} // namespace

/// <summary>
/// Entry point executing all IME and composition pipeline unit tests.
/// IME 單元測試進入點，執行所有 IME 與組字管線相關測試。
/// </summary>
/// <returns>Returns 0 when all tests pass; otherwise aborts non-zero. / 全數通過回傳 0，否則異常結束。</returns>
int main() {
#if defined(_WIN32)
    // Suppress Windows CRT error and assert modal dialogs, routing output to stderr so CI/automation does not hang
    // 抑制 Windows CRT 錯誤與斷言彈窗 (Modal Dialog)，直接輸出至 stderr 並以非零狀態碼結束，防止 CI/自動化測試掛起
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#if defined(_DEBUG)
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _set_error_mode(_OUT_TO_STDERR);
#endif
#endif

    compat::println("=== 執行 CPPUI 文字輸入法 (IME) 與組字管線單元測試 ===");
    std::fflush(stdout);
    TestRawImeEventFactories();
    TestImeCompositionEventArgs();
    TestInputManagerImeDispatch();
    TestTextBoxCompositionLifecycle();
    TestTextBoxImeEdgeCases();
    TestTextBoxCompositionRenderingWithDisplayList();
    compat::println("=== 所有 IME 單元測試全數通過 (100% PASS) ===");
    std::fflush(stdout);
    return 0;
}
