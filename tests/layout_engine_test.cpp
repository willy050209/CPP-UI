// filepath: tests/layout_engine_test.cpp
/**
 * @file layout_engine_test.cpp
 * @brief Unit tests for Measure/Arrange layout constraints, panels (StackPanel, Border, Canvas), dirty tracking, and benchmark performance.
 *        Measure/Arrange 佈局約束、面板（StackPanel、Border、Canvas）與快取效能單元測試。
 */

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include "compat/Compat.hpp"
#include "ui/core/Visual.hpp"
#include "ui/core/UIElement.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/layout/Panel.hpp"
#include "ui/layout/StackPanel.hpp"
#include "ui/layout/Border.hpp"
#include "ui/layout/Canvas.hpp"
#include "ui/layout/LayoutManager.hpp"
#include "ui/controls/TextBlock.hpp"
#include "ui/rendering/DrawingContext.hpp"

/// <summary>
/// Entry point executing M4 layout engine, visual tree, dirty tracking, and benchmark tests.
/// 測試進入點，執行 M4 佈局引擎、視覺樹、髒區域隔離追蹤與效能壓測單元測試。
/// </summary>
/// <returns>Returns 0 on success. / 全數通過回傳 0。</returns>
int main() {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace controls = cppui::controls;
    namespace rendering = cppui::rendering;

    compat::println("=================================================");
    compat::println(" [CPPUI M4] Layout Engine & Visual Tree Tests    ");
    compat::println("=================================================");

    // -------------------------------------------------------------------------
    // Test 1: Measure/Arrange geometry constraints verification
    // Test 1: Measure/Arrange 幾何約束數學驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 1] Measure & Arrange Geometry Constraints...");
    {
        const auto element = std::make_shared<core::UIElement>();
        element->SetMargin(core::Thickness(10.0f, 5.0f, 10.0f, 5.0f)); // H: 20, V: 10
        element->SetWidth(100.0f);
        element->SetHeight(50.0f);
        element->SetMinWidth(50.0f);
        element->SetMaxWidth(200.0f);

        // Measure with large available size
        // 使用充足的可用尺寸進行測量
        element->Measure(core::Size(500.0f, 500.0f));
        core::Size desired = element->GetDesiredSize();
        // Width = 100 + Margin(20) = 120, Height = 50 + Margin(10) = 60
        // 寬度 = 100 + Margin(20) = 120，高度 = 50 + Margin(10) = 60
        assert(std::abs(desired.width - 120.0f) < 0.001f);
        assert(std::abs(desired.height - 60.0f) < 0.001f);

        // Arrange in a 300x200 slot
        // 在 300x200 槽位中進行排列
        element->Arrange(core::Rect(0.0f, 0.0f, 300.0f, 200.0f));
        [[maybe_unused]] const core::Rect renderBounds = element->GetRenderBounds();
        // Since Stretch is default, explicit Width/Height are honored
        // 預設雖為 Stretch，但顯式設定 Width/Height 時優先採用固定尺寸
        assert(std::abs(renderBounds.width - 100.0f) < 0.001f);
        assert(std::abs(renderBounds.height - 50.0f) < 0.001f);
        assert(std::abs(renderBounds.x - 10.0f) < 0.001f); // margin left / 左外距
        assert(std::abs(renderBounds.y - 5.0f) < 0.001f);  // margin top / 上外距

        // Test MinWidth clamp
        // 測試 MinWidth 夾緊約束
        element->SetWidth(30.0f); // below MinWidth(50) / 低於最小寬度 50
        element->Measure(core::Size(500.0f, 500.0f));
        desired = element->GetDesiredSize();
        assert(std::abs(desired.width - 70.0f) < 0.001f); // 50 + 20

        compat::println("  [PASS] Element desired size and clamp constraints verified.");
    }

    // -------------------------------------------------------------------------
    // Test 2: Horizontal & Vertical alignment solver verification
    // Test 2: Horizontal & Vertical Alignment 對齊求解驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 2] Alignment Solvers (Left, Center, Right, Stretch)...");
    {
        // Parent slot: 400 x 300, child: 100 x 50, margin: 0
        // 父槽位: 400 x 300，子項: 100 x 50，外距: 0
        const auto child = std::make_shared<core::UIElement>();
        child->SetWidth(100.0f);
        child->SetHeight(50.0f);

        // 1. Center / Center
        // 1. 水平置中 / 垂直置中
        child->SetHorizontalAlignment(layout::HorizontalAlignment::Center);
        child->SetVerticalAlignment(layout::VerticalAlignment::Center);
        child->Measure(core::Size(400.0f, 300.0f));
        child->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        core::Rect b = child->GetRenderBounds();
        // X = (400 - 100) / 2 = 150, Y = (300 - 50) / 2 = 125
        assert(std::abs(b.x - 150.0f) < 0.001f);
        assert(std::abs(b.y - 125.0f) < 0.001f);

        // 2. Right / Bottom
        // 2. 靠右 / 靠下
        child->SetHorizontalAlignment(layout::HorizontalAlignment::Right);
        child->SetVerticalAlignment(layout::VerticalAlignment::Bottom);
        child->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        b = child->GetRenderBounds();
        // X = 400 - 100 = 300, Y = 300 - 50 = 250
        assert(std::abs(b.x - 300.0f) < 0.001f);
        assert(std::abs(b.y - 250.0f) < 0.001f);

        // 3. Stretch without fixed dimensions
        // 3. 無固定尺寸時之 Stretch 延展對齊
        const auto stretchChild = std::make_shared<core::UIElement>();
        stretchChild->SetMargin(core::Thickness(10.0f, 10.0f, 10.0f, 10.0f));
        stretchChild->SetHorizontalAlignment(layout::HorizontalAlignment::Stretch);
        stretchChild->SetVerticalAlignment(layout::VerticalAlignment::Stretch);
        stretchChild->Measure(core::Size(400.0f, 300.0f));
        stretchChild->Arrange(core::Rect(0.0f, 0.0f, 400.0f, 300.0f));
        b = stretchChild->GetRenderBounds();
        // X = 10, Y = 10, Width = 380, Height = 280
        assert(std::abs(b.x - 10.0f) < 0.001f);
        assert(std::abs(b.y - 10.0f) < 0.001f);
        assert(std::abs(b.width - 380.0f) < 0.001f);
        assert(std::abs(b.height - 280.0f) < 0.001f);

        compat::println("  [PASS] Alignment offsets and stretch boundaries accurately calculated.");
    }

    // -------------------------------------------------------------------------
    // Test 3: StackPanel linear flow layout verification
    // Test 3: StackPanel 線性流式佈局驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 3] StackPanel Linear Flow Layout & Spacing...");
    {
        const auto stack = std::make_shared<layout::StackPanel>();
        stack->SetOrientation(layout::Orientation::Vertical);
        stack->SetSpacing(10.0f);

        const auto c1 = std::make_shared<core::UIElement>(); c1->SetHeight(30.0f); c1->SetWidth(100.0f);
        const auto c2 = std::make_shared<core::UIElement>(); c2->SetHeight(40.0f); c2->SetWidth(150.0f);
        const auto c3 = std::make_shared<core::UIElement>(); c3->SetHeight(50.0f); c3->SetWidth(120.0f);

        stack->AddChild(c1);
        stack->AddChild(c2);
        stack->AddChild(c3);

        stack->Measure(core::Size(500.0f, 500.0f));
        [[maybe_unused]] const core::Size desired = stack->GetDesiredSize();
        // Total Height = 30 + 10 + 40 + 10 + 50 = 140; Max Width = 150
        // 總高度 = 30 + 10 + 40 + 10 + 50 = 140；最大寬度 = 150
        assert(std::abs(desired.height - 140.0f) < 0.001f);
        assert(std::abs(desired.width - 150.0f) < 0.001f);

        stack->Arrange(core::Rect(0.0f, 0.0f, 200.0f, 300.0f));
        // Verify child positions
        // 驗證子元素位置偏移
        assert(std::abs(c1->GetVisualOffset().y - 0.0f) < 0.001f);
        assert(std::abs(c2->GetVisualOffset().y - 40.0f) < 0.001f); // 30 + 10
        assert(std::abs(c3->GetVisualOffset().y - 90.0f) < 0.001f); // 40 + 40 + 10

        // Test Collapsed child
        // 測試 Collapsed 隱藏子元素不佔空間
        const auto cCollapsed = std::make_shared<core::UIElement>();
        cCollapsed->SetHeight(100.0f);
        cCollapsed->SetVisibility(layout::Visibility::Collapsed);
        stack->AddChild(cCollapsed);

        stack->Measure(core::Size(500.0f, 500.0f));
        assert(std::abs(stack->GetDesiredSize().height - 140.0f) < 0.001f);

        // Test Horizontal StackPanel
        // 測試水平方向 StackPanel
        const auto hstack = std::make_shared<layout::StackPanel>();
        hstack->SetOrientation(layout::Orientation::Horizontal);
        hstack->SetSpacing(5.0f);
        const auto hc1 = std::make_shared<core::UIElement>(); hc1->SetWidth(40.0f); hc1->SetHeight(20.0f);
        const auto hc2 = std::make_shared<core::UIElement>(); hc2->SetWidth(60.0f); hc2->SetHeight(25.0f);
        hstack->AddChild(hc1);
        hstack->AddChild(hc2);

        hstack->Measure(core::Size(500.0f, 500.0f));
        assert(std::abs(hstack->GetDesiredSize().width - 105.0f) < 0.001f); // 40 + 5 + 60
        assert(std::abs(hstack->GetDesiredSize().height - 25.0f) < 0.001f);

        compat::println("  [PASS] StackPanel vertical/horizontal flow with spacing verified.");
    }

    // -------------------------------------------------------------------------
    // Test 4: Border container bounds & insetting verification
    // Test 4: Border 裝飾容器邊界驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 4] Border Container & Content Insetting...");
    {
        const auto border = std::make_shared<layout::Border>();
        border->SetBorderThickness(core::Thickness(2.0f, 2.0f, 2.0f, 2.0f));
        border->SetPadding(core::Thickness(8.0f, 8.0f, 8.0f, 8.0f));
        border->SetCornerRadius(4.0f);
        border->SetBackground(core::Color(240, 240, 240, 255));
        border->SetBorderBrush(core::Color(60, 60, 60, 255));

        const auto child = std::make_shared<core::UIElement>();
        child->SetWidth(80.0f);
        child->SetHeight(40.0f);
        border->SetChild(child);

        border->Measure(core::Size(500.0f, 500.0f));
        [[maybe_unused]] const core::Size desired = border->GetDesiredSize();
        // Extra H = 2*2 + 8*2 = 20; Extra V = 2*2 + 8*2 = 20
        // Desired = (80 + 20, 40 + 20) = (100, 60)
        assert(std::abs(desired.width - 100.0f) < 0.001f);
        assert(std::abs(desired.height - 60.0f) < 0.001f);

        border->Arrange(core::Rect(10.0f, 10.0f, 120.0f, 80.0f));
        // Child should be arranged inside (border + padding) = (10, 10) offset
        // 子元素應排列於 (border + padding) = (10, 10) 內縮偏移處
        [[maybe_unused]] const core::Point childOffset = child->GetVisualOffset();
        assert(std::abs(childOffset.x - 10.0f) < 0.001f);
        assert(std::abs(childOffset.y - 10.0f) < 0.001f);

        // Verify OnRender produces DrawRoundedRect ops
        // 驗證 OnRender 產生 DrawRoundedRect 指令
        rendering::DisplayList dl;
        rendering::DrawingContext dc(dl);
        border->Render(dc);
        assert(dl.GetOpCount() >= 2); // Background and Border strokes / 背景與邊框繪製指令

        compat::println("  [PASS] Border padding insets and render command generation verified.");
    }

    // -------------------------------------------------------------------------
    // Test 5: Canvas absolute positioning verification
    // Test 5: Canvas 絕對定位驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 5] Canvas Absolute Positioning...");
    {
        const auto canvas = std::make_shared<layout::Canvas>();
        const auto c1 = std::make_shared<core::UIElement>();
        c1->SetWidth(50.0f); c1->SetHeight(50.0f);
        layout::Canvas::SetLeft(*c1, 30.0f);
        layout::Canvas::SetTop(*c1, 40.0f);

        const auto c2 = std::make_shared<core::UIElement>();
        c2->SetWidth(80.0f); c2->SetHeight(60.0f);
        layout::Canvas::SetLeft(*c2, 120.0f);
        layout::Canvas::SetTop(*c2, 200.0f);

        canvas->AddChild(c1);
        canvas->AddChild(c2);

        canvas->Measure(core::Size(500.0f, 500.0f));
        canvas->Arrange(core::Rect(0.0f, 0.0f, 500.0f, 500.0f));

        assert(std::abs(c1->GetVisualOffset().x - 30.0f) < 0.001f);
        assert(std::abs(c1->GetVisualOffset().y - 40.0f) < 0.001f);
        assert(std::abs(c2->GetVisualOffset().x - 120.0f) < 0.001f);
        assert(std::abs(c2->GetVisualOffset().y - 200.0f) < 0.001f);

        compat::println("  [PASS] Canvas attached properties Left and Top verified.");
    }

    // -------------------------------------------------------------------------
    // Test 6: Dirty tracking isolation invariant
    // Test 6: Dirty Tracking 隔離性斷言 (Dirty Isolation Assert)
    // -------------------------------------------------------------------------
    compat::println("[Test 6] Dirty Tracking Isolation Invariant...");
    {
        const auto root = std::make_shared<layout::Border>();
        const auto stack = std::make_shared<layout::StackPanel>();
        const auto textBlock = std::make_shared<controls::TextBlock>("Clean State");

        stack->AddChild(textBlock);
        root->SetChild(stack);

        layout::LayoutManager& lm = layout::LayoutManager::Get();
        lm.ResetStats();
        lm.UpdateLayout(*root, core::Size(600.0f, 400.0f));

        // Initial pass completed
        // 初始排版已完成
        assert(root->IsMeasureValid());
        assert(root->IsArrangeValid());
        assert(textBlock->IsMeasureValid());
        assert(textBlock->IsArrangeValid());
        assert(lm.GetStats().totalMeasures == 1);
        assert(lm.GetStats().totalArranges == 1);

        // 1. Invalidate Visual ONLY by changing Foreground color
        // 1. 僅透過變更前景顏色來標記視覺髒狀態
        textBlock->SetForeground(core::Color(255, 0, 0, 255));
        // Strict Invariant: Measure & Arrange MUST remain valid
        // 嚴格不變量：Measure 與 Arrange 必須保持有效
        assert(textBlock->IsMeasureValid());
        assert(textBlock->IsArrangeValid());
        assert(!textBlock->IsVisualValid());
        assert(root->IsMeasureValid());
        assert(root->IsArrangeValid());

        // UpdateLayout must NOT trigger Measure or Arrange
        // UpdateLayout 絕不可觸發 Measure 或 Arrange
        lm.UpdateLayout(*root, core::Size(600.0f, 400.0f));
        assert(lm.GetStats().totalMeasures == 1);
        assert(lm.GetStats().totalArranges == 1);

        // 2. Invalidate Measure by changing Text content
        // 2. 透過變更文字內容標記 Measure 無效
        textBlock->SetText("Dirty State Triggered");
        // Must invalidate TextBlock and bubble up to Stack and Root
        // 必須使 TextBlock 失效並向上冒泡傳遞至 Stack 與 Root
        assert(!textBlock->IsMeasureValid());
        assert(!textBlock->IsArrangeValid());
        assert(!stack->IsMeasureValid());
        assert(!root->IsMeasureValid());

        // UpdateLayout now runs Measure & Arrange pass
        // 此時 UpdateLayout 執行 Measure 與 Arrange 階段
        lm.UpdateLayout(*root, core::Size(600.0f, 400.0f));
        assert(lm.GetStats().totalMeasures == 2);
        assert(lm.GetStats().totalArranges == 2);
        assert(root->IsMeasureValid());
        assert(root->IsArrangeValid());

        compat::println("  [PASS] Dirty tracking isolation: Color changes never trigger layout recalc.");
    }

    // -------------------------------------------------------------------------
    // Test 7: DisplayList hierarchical rendering & HitTest verification
    // Test 7: DisplayList 遞迴渲染與 HitTest 幾何命中驗證
    // -------------------------------------------------------------------------
    compat::println("[Test 7] DisplayList Hierarchical Rendering & HitTest...");
    {
        const auto root = std::make_shared<layout::StackPanel>();
        root->SetOrientation(layout::Orientation::Vertical);

        const auto item1 = std::make_shared<core::UIElement>();
        item1->SetWidth(100.0f); item1->SetHeight(50.0f);

        const auto item2 = std::make_shared<core::UIElement>();
        item2->SetWidth(100.0f); item2->SetHeight(50.0f);

        root->AddChild(item1);
        root->AddChild(item2);

        root->Measure(core::Size(400.0f, 400.0f));
        root->Arrange(core::Rect(10.0f, 20.0f, 400.0f, 400.0f));

        // Coordinate transforms
        // 座標轉換驗證
        const core::Point ptInItem2(10.0f, 15.0f);
        [[maybe_unused]] const core::Point screenPt = item2->PointToScreen(ptInItem2);
        // Root is at (10, 20). item2 is at Y = 50 relative to root.
        // Screen = (10 + 0 + 10, 20 + 50 + 15) = (20, 85)
        // Root 位於 (10, 20)，item2 相對 root 位於 Y = 50；螢幕座標為 (20, 85)
        assert(std::abs(screenPt.x - 20.0f) < 0.001f);
        assert(std::abs(screenPt.y - 85.0f) < 0.001f);

        // Hit Testing in local coordinates of root
        // 在 root 區域座標系中執行命中測試
        [[maybe_unused]] core::Visual* hitResult = root->HitTest(core::Point(50.0f, 25.0f));
        assert(hitResult == item1.get());

        hitResult = root->HitTest(core::Point(50.0f, 75.0f));
        assert(hitResult == item2.get());

        // Hit inside root container but outside items
        // 命中於 root 容器內但位於子項目之外
        hitResult = root->HitTest(core::Point(300.0f, 300.0f));
        assert(hitResult == root.get());

        // Hit completely outside root
        // 完全位於 root 之外
        hitResult = root->HitTest(core::Point(500.0f, 500.0f));
        assert(hitResult == nullptr);

        compat::println("  [PASS] Coordinate mapping and reverse Z-order HitTesting verified.");
    }

    // -------------------------------------------------------------------------
    // Test 8: Layout engine stress benchmark (10,000 elements)
    // Test 8: 排版引擎壓力測試 (Stress Benchmark 10,000 Elements)
    // -------------------------------------------------------------------------
    compat::println("[Test 8] Layout Engine Stress Benchmark (10,000 Elements)...");
    {
        constexpr std::size_t branchCount = 100;
        constexpr std::size_t itemsPerBranch = 100; // 100 * 100 = 10,000 elements
        const auto mainContainer = std::make_shared<layout::StackPanel>();
        mainContainer->SetOrientation(layout::Orientation::Vertical);

        for (std::size_t i = 0; i < branchCount; ++i) {
            const auto branch = std::make_shared<layout::StackPanel>();
            branch->SetOrientation(layout::Orientation::Horizontal);
            for (std::size_t j = 0; j < itemsPerBranch; ++j) {
                const auto leaf = std::make_shared<core::UIElement>();
                leaf->SetWidth(10.0f);
                leaf->SetHeight(5.0f);
                branch->AddChild(leaf);
            }
            mainContainer->AddChild(branch);
        }

        auto start = std::chrono::high_resolution_clock::now();
        mainContainer->Measure(core::Size(1920.0f, 1080.0f));
        mainContainer->Arrange(core::Rect(0.0f, 0.0f, 1920.0f, 1080.0f));
        auto end = std::chrono::high_resolution_clock::now();
        const double initialMs = std::chrono::duration<double, std::milli>(end - start).count();

        // Cached pass
        // 快取命中重測
        start = std::chrono::high_resolution_clock::now();
        mainContainer->Measure(core::Size(1920.0f, 1080.0f));
        mainContainer->Arrange(core::Rect(0.0f, 0.0f, 1920.0f, 1080.0f));
        end = std::chrono::high_resolution_clock::now();
        const double cachedMs = std::chrono::duration<double, std::milli>(end - start).count();

        compat::println("  [PASS] 10,000 Elements Initial Layout: {:.2f} ms", initialMs);
        compat::println("  [PASS] 10,000 Elements Cached Pass:     {:.4f} ms", cachedMs);
        assert(cachedMs < initialMs);
    }

    compat::println("=================================================");
    compat::println(" ALL M4 LAYOUT ENGINE TESTS PASSED!              ");
    compat::println("=================================================");
    return 0;
}
