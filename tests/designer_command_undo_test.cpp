// filepath: tests/designer_command_undo_test.cpp
/**
 * @file designer_command_undo_test.cpp
 * @brief Unit tests for Undo/Redo command state machine, subtree preservation,
 *        command coalescing, save-point dirty tracking, and 500-step randomized fuzzing.
 *        Undo/Redo 命令狀態機、子樹保留、命令合併與 500 步隨機 Fuzzing 壓力測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace {

/// <summary>
/// Verifies atomic AddWidget, SetProperty, and RemoveWidget Undo/Redo transitions.
/// 驗證原子命令 AddWidget、SetProperty 與 RemoveWidget 的 Undo/Redo 狀態轉移。
/// </summary>
static auto TestAtomicCommandUndoRedo() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestAtomicCommandUndoRedo ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    designer::CommandHistoryManager history;

    // 1. AddWidgetCommand
    // 1. 新增元件命令
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button1");
    const std::string btnUuid = btn->GetUuid();
    auto addCmd = std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(btn));
    assert(history.Execute(doc, std::move(addCmd)).has_value());
    assert(doc.GetRoot()->GetChildCount() == 1);
    assert(doc.FindByUuid(btnUuid) != nullptr);

    // 2. SetPropertyCommand
    // 2. 設定屬性命令
    auto setPropCmd = std::make_unique<designer::SetPropertyCommand>(btnUuid, "Width", designer::PropertyValue(150.0));
    assert(history.Execute(doc, std::move(setPropCmd)).has_value());
    assert(doc.FindByUuid(btnUuid)->GetProperty("Width")->Get<double>().value() == 150.0);

    // 3. Undo SetPropertyCommand
    // 3. 撤銷 SetPropertyCommand
    assert(history.CanUndo());
    assert(history.Undo(doc).has_value());
    assert(!doc.FindByUuid(btnUuid)->GetProperty("Width").has_value());

    // 4. Redo SetPropertyCommand
    // 4. 重做 SetPropertyCommand
    assert(history.CanRedo());
    assert(history.Redo(doc).has_value());
    assert(doc.FindByUuid(btnUuid)->GetProperty("Width")->Get<double>().value() == 150.0);

    // 5. RemoveWidgetCommand
    // 5. 移除元件命令
    auto rmCmd = std::make_unique<designer::RemoveWidgetCommand>(rootUuid, btnUuid);
    assert(history.Execute(doc, std::move(rmCmd)).has_value());
    assert(doc.GetRoot()->GetChildCount() == 0);
    assert(doc.FindByUuid(btnUuid) == nullptr);

    // 6. Undo RemoveWidgetCommand (deep subtree and original UUID must be restored intact)
    // 6. 撤銷 RemoveWidgetCommand (深層子樹與原始 UUID 必須完整還原)
    assert(history.Undo(doc).has_value());
    assert(doc.GetRoot()->GetChildCount() == 1);
    [[maybe_unused]] designer::WidgetNode* const restoredBtn = doc.FindByUuid(btnUuid);
    assert(restoredBtn != nullptr);
    assert(restoredBtn->GetProperty("Width")->Get<double>().value() == 150.0);

    // 7. Undo all the way back to initial empty state
    // 7. 全部 Undo 回到最初空白狀態
    assert(history.Undo(doc).has_value()); // undo SetProperty
    assert(history.Undo(doc).has_value()); // undo AddWidget
    assert(doc.GetRoot()->GetChildCount() == 0);
    assert(!history.CanUndo());
}

/// <summary>
/// Verifies batch MacroCommand single-step Undo/Redo across multiple child additions.
/// 驗證 MacroCommand 批次操作於單次 Undo/Redo 之原子性還原與重做。
/// </summary>
static auto TestMacroCommand() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestMacroCommand ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    designer::CommandHistoryManager history;

    // Bundle 3 button additions into a single MacroCommand
    // 打包批次新增 3 個按鈕為單一 MacroCommand
    auto macro = std::make_unique<designer::MacroCommand>("批次新增按鈕");
    auto b1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    auto b2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn2");
    auto b3 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn3");

    const std::string b1Uuid = b1->GetUuid();
    const std::string b2Uuid = b2->GetUuid();
    const std::string b3Uuid = b3->GetUuid();

    macro->AddCommand(std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(b1)));
    macro->AddCommand(std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(b2)));
    macro->AddCommand(std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(b3)));

    assert(history.Execute(doc, std::move(macro)).has_value());
    assert(doc.GetRoot()->GetChildCount() == 3);

    // Single Undo must revert all 3 buttons together
    // 單次 Undo 必須一次性還原整批 3 個按鈕
    assert(history.Undo(doc).has_value());
    assert(doc.GetRoot()->GetChildCount() == 0);

    // Single Redo must restore all 3 buttons together
    // 單次 Redo 必須一次性重新加入 3 個按鈕
    assert(history.Redo(doc).has_value());
    assert(doc.GetRoot()->GetChildCount() == 3);
    assert(doc.FindByUuid(b1Uuid) != nullptr);
    assert(doc.FindByUuid(b2Uuid) != nullptr);
    assert(doc.FindByUuid(b3Uuid) != nullptr);
}

/// <summary>
/// Verifies rapid consecutive SetPropertyCommands coalesce into a single undo entry.
/// 驗證短時間連續 SetPropertyCommand 自動合併 (Coalescing) 與單步復原。
/// </summary>
static auto TestCommandCoalescing() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestCommandCoalescing ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    designer::CommandHistoryManager history;

    auto slider = std::make_unique<designer::WidgetNode>(designer::NodeType::Slider, "slider1");
    const std::string sliderUuid = slider->GetUuid();
    assert(history.Execute(doc, std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(slider))).has_value());

    // 50 rapid consecutive drag value updates (triggers coalescing within 300ms window)
    // 連續 50 次微小拖曳數值變更 (間隔極短，觸發 Coalescing 合併)
    for (std::int32_t i = 1; i <= 50; ++i) {
        auto cmd = std::make_unique<designer::SetPropertyCommand>(sliderUuid, "Value", designer::PropertyValue(static_cast<double>(i)));
        assert(history.Execute(doc, std::move(cmd)).has_value());
    }

    // All 50 updates coalesce into 1 SetProperty command (total history = 1 Add + 1 SetProperty = 2)
    // 由於所有 50 次操作在 300ms 閾值內連續發生，歷史記錄中應合併為 1 個 SetProperty 命令
    assert(history.GetUndoCount() == 2);
    assert(doc.FindByUuid(sliderUuid)->GetProperty("Value")->Get<double>().value() == 50.0);

    // Single Undo reverts directly to initial state (no Value property)
    // 單次 Undo 直接退回最原始數值 (尚未設定 Value 屬性)
    assert(history.Undo(doc).has_value());
    assert(!doc.FindByUuid(sliderUuid)->GetProperty("Value").has_value());

    // Single Redo restores final value 50.0
    // 單次 Redo 直接恢復到最終數值 50.0
    assert(history.Redo(doc).has_value());
    assert(doc.FindByUuid(sliderUuid)->GetProperty("Value")->Get<double>().value() == 50.0);
}

/// <summary>
/// Verifies save-point marking and automatic IsDirty tracking across Undo/Redo.
/// 驗證存檔點標記 (SetSavePoint) 與 Undo/Redo 期間之髒狀態追蹤。
/// </summary>
static auto TestSavePointAndDirtyTracking() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestSavePointAndDirtyTracking ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    designer::CommandHistoryManager history;
    assert(!history.IsDirty());

    // Execute command -> becomes dirty
    // 執行操作 -> 變為 Dirty
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn");
    const std::string btnUuid = btn->GetUuid();
    assert(history.Execute(doc, std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(btn))).has_value());
    assert(history.IsDirty());

    // Save point -> becomes clean
    // 存檔 (SetSavePoint) -> 恢復為 Not Dirty
    history.SetSavePoint();
    assert(!history.IsDirty());

    // Modify again -> becomes dirty
    // 再次修改 -> 變為 Dirty
    assert(history.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btnUuid, "Width", designer::PropertyValue(100.0))).has_value());
    assert(history.IsDirty());

    // Undo back to save point -> automatically becomes clean
    // Undo 回到存檔點 -> 自動變回 Not Dirty!
    assert(history.Undo(doc).has_value());
    assert(!history.IsDirty());

    // Redo past save point -> becomes dirty again
    // Redo 離開存檔點 -> 再次變為 Dirty
    assert(history.Redo(doc).has_value());
    assert(history.IsDirty());
}

/// <summary>
/// Executes 500 randomized Add/Modify/Remove operations and verifies full Undo/Redo symmetry.
/// 執行 500 步隨機新增/修改/刪除操作序列並驗證完整 Undo/Redo 對稱性。
/// </summary>
static auto TestFuzzing500StepsStress() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestFuzzing500StepsStress (500-step randomized stress test) ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    // Expand stack capacity to accommodate 500 steps
    // 擴大堆疊以容納 500 步
    designer::CommandHistoryManager history(1000);

    // Fixed seed for deterministic reproducibility
    // 固定種子確保可重複性
    std::mt19937 rng(12345);
    std::vector<std::string> activeUuids;

    // Execute 500 randomized steps
    // 執行 500 步隨機操作序列
    for (std::int32_t step = 0; step < 500; ++step) {
        const std::uint32_t op = rng() % 3U;

        if (op == 0U || activeUuids.empty()) {
            // Add Button or TextBlock
            // 新增按鈕或文字塊
            const designer::NodeType t = (rng() % 2U == 0U) ? designer::NodeType::Button : designer::NodeType::TextBlock;
            auto node = std::make_unique<designer::WidgetNode>(t, "node_" + std::to_string(step));
            const std::string u = node->GetUuid();
            auto cmd = std::make_unique<designer::AddWidgetCommand>(rootUuid, std::move(node));
            if (history.Execute(doc, std::move(cmd)).has_value()) {
                activeUuids.push_back(u);
            }
        } else if (op == 1U && !activeUuids.empty()) {
            // Modify random node property
            // 修改隨機節點屬性
            const std::size_t idx = rng() % activeUuids.size();
            const std::string u = activeUuids[idx];
            const double w = static_cast<double>((rng() % 500U) + 10U);
            auto cmd = std::make_unique<designer::SetPropertyCommand>(u, "Width", designer::PropertyValue(w));
            static_cast<void>(history.Execute(doc, std::move(cmd)));
        } else if (op == 2U && activeUuids.size() > 1) {
            // Remove random node
            // 刪除隨機節點
            const std::size_t idx = rng() % activeUuids.size();
            const std::string u = activeUuids[idx];
            auto cmd = std::make_unique<designer::RemoveWidgetCommand>(rootUuid, u);
            if (history.Execute(doc, std::move(cmd)).has_value()) {
                activeUuids.erase(activeUuids.begin() + static_cast<std::ptrdiff_t>(idx));
            }
        }
    }

    const std::size_t totalStepsExecuted = history.GetUndoCount();
    assert(totalStepsExecuted > 0);

    // Undo all steps back to initial empty state
    // 全部撤銷至初始狀態
    for (std::size_t i = 0; i < totalStepsExecuted; ++i) {
        assert(history.CanUndo());
        assert(history.Undo(doc).has_value());
    }
    assert(!history.CanUndo());
    // Initial state must have 0 children
    // 初始狀態子節點必須為 0
    assert(doc.GetRoot()->GetChildCount() == 0);

    // Redo all steps back to final state
    // 全部重做至最終狀態
    for (std::size_t i = 0; i < totalStepsExecuted; ++i) {
        assert(history.CanRedo());
        assert(history.Redo(doc).has_value());
    }
    assert(!history.CanRedo());
    assert(doc.GetRoot()->GetChildCount() == activeUuids.size());
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==================================================");
    compat::println("Starting designer_command_undo_test...");
    compat::println("==================================================");

    TestAtomicCommandUndoRedo();
    TestMacroCommand();
    TestCommandCoalescing();
    TestSavePointAndDirtyTracking();
    TestFuzzing500StepsStress();

    compat::println("All designer_command_undo_test passed successfully!");
    return 0;
}
