// filepath: tests/usability_integration_test.cpp
/**
 * @file usability_integration_test.cpp
 * @brief Integration tests verifying the top-level umbrella header (ui/CppUI.hpp), subsystem completeness, and canonical app::Timer path.
 *        單元測試：驗證頂層全功能傘狀標頭檔 (ui/CppUI.hpp) 整合性、子系統完備性與 Timer 路徑單一性。
 */

#include <cassert>
#include <cstdint>
#include <memory>
#include <string>

// Include only the single top-level umbrella header
// 僅引入單一頂層聚合標頭
#include "ui/CppUI.hpp"

namespace cppui {
namespace test {

/// <summary>
/// Verifies core geometry/color types and primary controls via CppUI.hpp.
/// 透過 CppUI.hpp 驗證核心型別與主要控制項功能。
/// </summary>
static auto TestUmbrellaHeaderCoreAndControls() -> void {
    compat::println("[Test] 1. Verifying CppUI.hpp Core & Controls Subsystems...");

    // Core types
    // 核心型別
    const core::Point pt(10.0f, 20.0f);
    const core::Size sz(100.0f, 50.0f);
    [[maybe_unused]] const core::Rect rect(pt, sz);
    [[maybe_unused]] const core::Color col(255, 0, 128);
    assert(rect.width == 100.0f);
    assert(col.a == 255);

    // Control types
    // 控制項型別
    [[maybe_unused]] const auto btn = std::make_shared<controls::Button>("測試按鈕");
    [[maybe_unused]] const auto tb = std::make_shared<controls::TextBox>("初始文字");
    const auto combo = std::make_shared<controls::ComboBox>();
    combo->AddItem("項目 A");
    combo->AddItem("項目 B");
    combo->SetSelectedIndex(1);
    assert(combo->GetSelectedItem() == "項目 B");

    const auto grid = std::make_shared<controls::DataGrid>();
    grid->AddColumn("編號", controls::DataGridLength::Pixel(50.0f));
    grid->AddColumn("標題", controls::DataGridLength::Star(1.0f));
    grid->AddRow({ "101", "第一行資料" });
    assert(grid->GetRowCount() == 1);

    const auto tree = std::make_shared<controls::TreeView>();
    const auto rootNode = tree->AddRootItem("根節點");
    rootNode->AddItem("子節點");
    assert(tree->GetItems().size() == 1);

    compat::println("  -> PASSED: Core & Controls created and operated successfully via CppUI.hpp.");
}

/// <summary>
/// Verifies layout panels, virtualizing stack panel, LayoutManager, and app::Timer via CppUI.hpp.
/// 透過 CppUI.hpp 驗證佈局面板、虛擬化堆疊面板、LayoutManager 與 app::Timer。
/// </summary>
static auto TestUmbrellaHeaderLayoutAndApp() -> void {
    compat::println("[Test] 2. Verifying CppUI.hpp Layout, App & Timer Subsystems...");

    const auto panel = std::make_shared<layout::StackPanel>(layout::Orientation::Vertical);
    const auto btn = std::make_shared<controls::Button>("項目");
    panel->AddChild(btn);

    const auto vpanel = std::make_shared<layout::VirtualizingStackPanel>();
    vpanel->SetItemCount(500);
    assert(vpanel->GetItemCount() == 500);

    // Verify canonical app::Timer path works properly
    // 驗證唯一路徑 app::Timer 正確可用
    [[maybe_unused]] const auto timer = std::make_shared<app::Timer>(250);
    assert(timer->GetInterval() == 250);
    assert(!timer->IsEnabled());

    // Verify LayoutManager scheduling
    // 驗證佈局管理器調度
    layout::LayoutManager::Get().UpdateLayout(*panel, core::Size(800.0f, 600.0f));
    assert(panel->IsMeasureValid());
    assert(panel->IsArrangeValid());

    compat::println("  -> PASSED: Layout, App and app::Timer operated seamlessly.");
}

/// <summary>
/// Verifies graphics, diagnostics, and clipboard facade subsystems via CppUI.hpp.
/// 透過 CppUI.hpp 驗證向量繪圖、診斷與剪貼簿門面子系統。
/// </summary>
static auto TestUmbrellaHeaderGraphicsAndDiagnostics() -> void {
    compat::println("[Test] 3. Verifying Graphics, Diagnostics & PAL Facade...");

    // Vector graphics and bitmap
    // 向量繪圖與影像
    const auto bmp = std::make_shared<graphics::Bitmap>(32, 32);
    assert(bmp->GetWidth() == 32);
    graphics::Graphics g(bmp);
    g.Clear(graphics::Colors::Navy);

    // Diagnostics options and tracker
    // 診斷選項與追蹤器
    diagnostics::DiagnosticsOptions opts;
    opts.showFpsCounter = true;
    diagnostics::DirtyRectTracker::Get().SetOptions(opts);
    assert(diagnostics::DirtyRectTracker::Get().GetOptions().showFpsCounter);

    // Static clipboard facade
    // 剪貼簿靜態門面
    pal::Clipboard::SetText("CppUI.hpp 測試文字");
    assert(pal::Clipboard::ContainsText());
    assert(pal::Clipboard::GetText() == "CppUI.hpp 測試文字");

    compat::println("  -> PASSED: Graphics, Diagnostics & PAL operated seamlessly.");
}

} // namespace test
} // namespace cppui

/// <summary>
/// Entry point executing usability and developer experience integration tests.
/// 測試進入點，執行可用性與開發者體驗整合測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    compat::println("==========================================================");
    compat::println(" [CPPUI Test] Usability & Developer Experience Test       ");
    compat::println("==========================================================");

    cppui::test::TestUmbrellaHeaderCoreAndControls();
    cppui::test::TestUmbrellaHeaderLayoutAndApp();
    cppui::test::TestUmbrellaHeaderGraphicsAndDiagnostics();

    compat::println("==========================================================");
    compat::println(" ALL USABILITY & DX INTEGRATION TESTS PASSED (100%)       ");
    compat::println("==========================================================");
    return 0;
}
