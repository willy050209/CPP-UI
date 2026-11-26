// filepath: tests/diagnostics_test.cpp
/**
 * @file diagnostics_test.cpp
 * @brief Unit tests for Diagnostics and DevTools (DirtyRectTracker, VisualTreeInspector).
 *        診斷與開發者工具 (DirtyRectTracker, VisualTreeInspector) 單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/controls/Button.hpp"
#include "ui/diagnostics/DiagnosticsOptions.hpp"
#include "ui/diagnostics/DirtyRectTracker.hpp"
#include "ui/diagnostics/VisualTreeInspector.hpp"
#include "ui/layout/StackPanel.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

namespace {

/// <summary>
/// Verifies DirtyRectTracker options, dirty rect recording, FPS updates, and overlay clearing.
/// 驗證 DirtyRectTracker 選項設定、重繪區域記錄、FPS 更新與關閉清空行為。
/// </summary>
static auto TestDirtyRectTracker() -> void {
    namespace core = cppui::core;
    namespace diagnostics = cppui::diagnostics;

    auto& tracker = diagnostics::DirtyRectTracker::Get();

    diagnostics::DiagnosticsOptions opts;
    opts.enableDirtyRectOverlay = true;
    opts.showFpsCounter = true;
    opts.overlayDurationMs = 300;
    tracker.SetOptions(opts);

    assert(tracker.GetOptions().enableDirtyRectOverlay);
    assert(tracker.GetOptions().showFpsCounter);
    assert(tracker.GetOptions().overlayDurationMs == 300);

    tracker.ClearDirtyRects();
    assert(tracker.GetDirtyRectCount() == 0);

    // Record valid dirty rect
    // 記錄有效重繪區域
    tracker.RecordDirtyRect(core::Rect(10.0f, 20.0f, 200.0f, 150.0f));
    assert(tracker.GetDirtyRectCount() == 1);

    // Ignore zero-area invalid rect
    // 忽略無效尺寸
    tracker.RecordDirtyRect(core::Rect(0.0f, 0.0f, 0.0f, 0.0f));
    assert(tracker.GetDirtyRectCount() == 1);

    // Record overlapping and out-of-bounds dirty rects and verify zero-alloc MergeDirtyRects
    // 記錄重疊與超界矩形，驗證零配置 MergeDirtyRects 裁剪與合併
    tracker.Preallocate(32);
    tracker.RecordDirtyRect(core::Rect(50.0f, 20.0f, 60.0f, 40.0f));
    tracker.RecordDirtyRect(core::Rect(300.0f, 300.0f, 50.0f, 50.0f));
    const compat::span<const core::Rect> merged = tracker.MergeDirtyRects(core::Rect(0.0f, 0.0f, 200.0f, 200.0f));
    assert(merged.size() == 1);
    assert(merged[0].x == 10.0f && merged[0].y == 20.0f);
    assert(merged[0].Right() == 200.0f && merged[0].Bottom() == 170.0f);
    assert(tracker.GetMergedDirtyRects().size() == 1);

    // Update FPS counters
    // 更新 FPS
    for (std::int32_t i = 0; i < 60; ++i) {
        tracker.UpdateFps(1.0f / 60.0f);
    }
    assert(tracker.GetCurrentFps() > 0.0f);

    // Disabling overlay clears recorded dirty rects
    // 關閉重繪高亮時應清空記錄
    opts.enableDirtyRectOverlay = false;
    tracker.SetOptions(opts);
    assert(tracker.GetDirtyRectCount() == 0);

    compat::println("[PASS] TestDirtyRectTracker");
}

/// <summary>
/// Verifies VisualTreeInspector visibility toggling, picker mode, and visual tree traversal.
/// 驗證 VisualTreeInspector 顯示切換、拾取模式與視覺樹走訪結構。
/// </summary>
static auto TestVisualTreeInspector() -> void {
    namespace controls = cppui::controls;
    namespace layout = cppui::layout;
    namespace diagnostics = cppui::diagnostics;

    auto& inspector = diagnostics::VisualTreeInspector::Get();

    inspector.SetVisible(false);
    assert(!inspector.IsVisible());

    inspector.Toggle();
    assert(inspector.IsVisible());

    inspector.Toggle();
    assert(!inspector.IsVisible());

    // Picker mode
    // 吸管拾取模式
    inspector.EnablePickerMode(true);
    assert(inspector.IsPickerModeEnabled());

    const auto rootPanel = std::make_shared<layout::StackPanel>();
    const auto btn1 = std::make_shared<controls::Button>("Click Me");
    const auto btn2 = std::make_shared<controls::Button>("Cancel");
    rootPanel->AddChild(btn1);
    rootPanel->AddChild(btn2);

    inspector.SetHoveredElement(btn1.get());
    inspector.InspectElement(btn1.get());
    assert(inspector.GetInspectedElement() == btn1.get());

    // Traverse visual tree (StackPanel, Button 1, Button 1's TextBlock, Button 2, Button 2's TextBlock)
    // 遍歷視覺樹結構 (包含 StackPanel, Button 1, Button 1 內之 TextBlock, Button 2, Button 2 內之 TextBlock)
    [[maybe_unused]] const auto tree = inspector.BuildVisualTree(rootPanel.get());
    assert(tree.size() == 5);
    assert(tree[0].element == rootPanel.get());
    assert(tree[0].depth == 0);
    assert(tree[1].element == btn1.get());
    assert(tree[1].depth == 1);
    assert(tree[3].element == btn2.get());
    assert(tree[3].depth == 1);

    inspector.EnablePickerMode(false);
    assert(!inspector.IsPickerModeEnabled());
    inspector.SetVisible(false);

    compat::println("[PASS] TestVisualTreeInspector");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    TestDirtyRectTracker();
    TestVisualTreeInspector();
    compat::println("All Diagnostics Tests Passed Successfully!");
    return 0;
}
