// filepath: tests/designer_surface_test.cpp
/**
 * @file designer_surface_test.cpp
 * @brief Unit tests for CPPUI Designer Phase 3 visual Design Surface covering SelectionModel,
 *        DesignerHitTest, SnapEngine, pointer drag/resize/rubber-band interactions,
 *        viewport scrolling, and AutoSize reset on manual resize.
 *        CPPUI Designer 階段 3 視覺化畫布設計表面 (Design Surface) 單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/input/PointerEventArgs.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace {

/// <summary>
/// 1. Verifies SelectionModel single/multi-selection state and signal notifications.
/// 1. 驗證 SelectionModel 單選/多選狀態管理與信號通知。
/// </summary>
static auto TestSelectionModel() -> void {
    namespace core = cppui::core;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 1] SelectionModel State & Events...");

    surface::SelectionModel sm;
    assert(sm.GetSelectionCount() == 0);
    assert(!sm.GetPrimarySelection().has_value());

    std::size_t signalCallCount = 0;
    std::vector<std::string> lastSelection;

    [[maybe_unused]] core::LifetimeToken token = core::LifetimeToken::Create();
    auto conn = sm.SelectionChangedSignal().Connect([&](const std::vector<std::string>& sel) -> void {
        signalCallCount++;
        lastSelection = sel;
    });

    // 1. Single selection
    // 1. 單選
    sm.SetSelection("node-1");
    assert(sm.GetSelectionCount() == 1);
    assert(sm.IsSelected("node-1"));
    assert(sm.GetPrimarySelection().value_or("") == "node-1");
    assert(signalCallCount == 1);
    assert(lastSelection.size() == 1 && lastSelection[0] == "node-1");

    // 2. Append multi-selection
    // 2. 多選追加
    sm.AddToSelection("node-2");
    assert(sm.GetSelectionCount() == 2);
    assert(sm.IsSelected("node-1"));
    assert(sm.IsSelected("node-2"));
    assert(sm.GetPrimarySelection().value_or("") == "node-2");
    assert(signalCallCount == 2);

    // 3. Remove specific item from selection
    // 3. 移除指定選取
    sm.RemoveFromSelection("node-1");
    assert(sm.GetSelectionCount() == 1);
    assert(!sm.IsSelected("node-1"));
    assert(sm.IsSelected("node-2"));
    assert(signalCallCount == 3);

    // 4. Clear selection
    // 4. 清空
    sm.ClearSelection();
    assert(sm.GetSelectionCount() == 0);
    assert(!sm.GetPrimarySelection().has_value());
    assert(signalCallCount == 4);

    compat::println("  [PASS] SelectionModel single/multi-selection & signals verified.");
}

/// <summary>
/// 2. Verifies 8-handle hit detection, handle cursor mapping, and hierarchical node hit testing.
/// 2. 驗證八向調整手柄命中檢測、游標對應與階層節點命中測試。
/// </summary>
static auto TestDesignerHitTest() -> void {
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 2] DesignerHitTest Handles & Cursors...");

    const core::Rect rect(100.0f, 100.0f, 200.0f, 80.0f);

    // Eight-handle hit detection
    // 八向 Handle 命中測試
    assert(surface::DesignerHitTest::HitTestHandle(rect, core::Point(100.0f, 100.0f)) == surface::HandleType::TopLeft);
    assert(surface::GetCursorForHandle(surface::HandleType::TopLeft) == controls::CursorType::SizeNWSE);

    assert(surface::DesignerHitTest::HitTestHandle(rect, core::Point(300.0f, 180.0f)) == surface::HandleType::BottomRight);
    assert(surface::GetCursorForHandle(surface::HandleType::BottomRight) == controls::CursorType::SizeNWSE);

    assert(surface::DesignerHitTest::HitTestHandle(rect, core::Point(200.0f, 100.0f)) == surface::HandleType::TopCenter);
    assert(surface::GetCursorForHandle(surface::HandleType::TopCenter) == controls::CursorType::SizeNS);

    assert(surface::DesignerHitTest::HitTestHandle(rect, core::Point(300.0f, 140.0f)) == surface::HandleType::MiddleRight);
    assert(surface::GetCursorForHandle(surface::HandleType::MiddleRight) == controls::CursorType::SizeWE);

    assert(surface::DesignerHitTest::HitTestHandle(rect, core::Point(200.0f, 140.0f)) == surface::HandleType::None);

    // Hierarchical node hit testing
    // 階層節點命中測試
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "canvasRoot");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "testBtn");
    const std::string btnUuid = btn->GetUuid();

    [[maybe_unused]] const auto addRes = root->AddChild(std::move(btn));
    assert(addRes.has_value());

    std::map<std::string, core::Rect> boundsMap;
    boundsMap[root->GetUuid()] = core::Rect(0.0f, 0.0f, 800.0f, 600.0f);
    boundsMap[btnUuid] = core::Rect(50.0f, 50.0f, 120.0f, 40.0f);

    // Hit inside Button
    // 命中按鈕內部
    [[maybe_unused]] designer::WidgetNode* const hit = surface::DesignerHitTest::HitTestNode(
        root.get(), boundsMap, core::Point(60.0f, 60.0f)
    );
    assert(hit != nullptr);
    assert(hit->GetUuid() == btnUuid);

    // Hit empty Canvas area
    // 命中 Canvas 空白處
    [[maybe_unused]] designer::WidgetNode* const hitCanvas = surface::DesignerHitTest::HitTestNode(
        root.get(), boundsMap, core::Point(300.0f, 300.0f)
    );
    assert(hitCanvas != nullptr);
    assert(hitCanvas->GetUuid() == root->GetUuid());

    // Outside Canvas bounds -> nullptr
    // 畫布外部未命中
    [[maybe_unused]] designer::WidgetNode* const hitNone = surface::DesignerHitTest::HitTestNode(
        root.get(), boundsMap, core::Point(900.0f, 900.0f)
    );
    assert(hitNone == nullptr);

    compat::println("  [PASS] Handle hit detection, cursors and hierarchical node hit tested.");
}

/// <summary>
/// 3. Verifies pure functional SnapEngine grid snapping and sibling smart guide alignment.
/// 3. 驗證純函數 SnapEngine 網格吸附與智慧導引線對齊計算。
/// </summary>
static auto TestSnapEngine() -> void {
    namespace core = cppui::core;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 3] SnapEngine Pure Functional Snapping & Smart Guides...");

    // 1. Grid snapping test (gridSize = 8.0, threshold = 6.0)
    // 1. 網格吸附測試 (gridSize = 8.0, threshold = 6.0)
    assert(surface::SnapEngine::SnapToGrid(15.0f, 8.0f, 6.0f) == 16.0f);
    assert(surface::SnapEngine::SnapToGrid(17.0f, 8.0f, 6.0f) == 16.0f);
    // Exceeds threshold: no snapping
    // 超出 threshold 不吸附
    assert(surface::SnapEngine::SnapToGrid(12.0f, 8.0f, 2.0f) == 12.0f);

    // 2. Smart sibling guide snapping (left-edge alignment)
    // 2. 智慧兄弟元件導引線吸附 (左緣對齊)
    const core::Rect target(98.0f, 50.0f, 100.0f, 40.0f); // X=98, 2px from sibling left X=100 / 差 2px 與 sibling 左緣 100 對齊
    const core::Rect sibling(100.0f, 150.0f, 120.0f, 40.0f);

    surface::SurfaceOptions opts;
    opts.snapThreshold = 5.0f;
    opts.snapToGuides = true;
    opts.snapToGrid = false; // Test guides in isolation / 單獨測試導引線

    const std::vector<core::Rect> sibList = { sibling };
    [[maybe_unused]] const surface::SnapResult res = surface::SnapEngine::CalculateSnap(target, sibList, opts);

    assert(res.snappedX == true);
    assert(res.snappedPos.x == 100.0f);
    assert(res.activeGuides.size() == 1);
    assert(res.activeGuides[0].orientation == surface::SnapOrientation::Vertical);
    assert(res.activeGuides[0].position == 100.0f);

    // 3. Vertical center-to-center snapping (distinct heights ensure only center aligns, not top/bottom edges)
    // 3. 垂直中心線 (Center-to-Center) 吸附 (使用不同高度確保僅 Center 對齊，頂底邊緣不吸附)
    const core::Rect target2(200.0f, 156.0f, 80.0f, 30.0f); // CenterY = 171
    const core::Rect sibling2(50.0f, 140.0f, 80.0f, 60.0f); // CenterY = 170 (1px diff), X separated by 70px
    const std::vector<core::Rect> sibList2 = { sibling2 };

    [[maybe_unused]] const surface::SnapResult res2 = surface::SnapEngine::CalculateSnap(target2, sibList2, opts);
    assert(res2.snappedX == false);
    assert(res2.snappedY == true);
    assert(res2.snappedPos.x == 200.0f);
    assert(res2.snappedPos.y == 155.0f);
    assert(res2.activeGuides.size() == 1);
    assert(res2.activeGuides[0].orientation == surface::SnapOrientation::Horizontal);
    assert(res2.activeGuides[0].position == 170.0f);

    compat::println("  [PASS] SnapEngine grid and smart guide calculations verified.");
}

/// <summary>
/// 4. Verifies DesignSurface pointer drag movement and AST Undo/Redo symmetry.
/// 4. 驗證 DesignSurface 滑鼠拖曳位移與完整 Undo/Redo 命令回溯。
/// </summary>
static auto TestDesignSurfacePointerDragAndUndo() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 4] DesignSurface Pointer Drag & Command Undo/Redo...");

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myButton");
    btn->SetProperty("Width", 120.0);
    btn->SetProperty("Height", 40.0);
    btn->SetAttachedProperty("Canvas.Left", 50.0);
    btn->SetAttachedProperty("Canvas.Top", 50.0);
    const std::string btnUuid = btn->GetUuid();

    [[maybe_unused]] const auto addRes = rootCanvas->AddChild(std::move(btn));
    assert(addRes.has_value());
    doc.SetRoot(std::move(rootCanvas));

    designer::CommandHistoryManager history;
    surface::DesignSurface designSurface(&doc, &history);
    designSurface.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
    designSurface.SetNodeBounds(btnUuid, core::Rect(50.0f, 50.0f, 120.0f, 40.0f));

    surface::SurfaceOptions opts = designSurface.GetOptions();
    opts.snapToGrid = false;
    designSurface.SetOptions(opts);

    // 1. Pointer pressed on button
    // 1. 滑鼠按下按鈕
    input::PointerEventArgs pressEvt(
        input::StandardEvents::PointerPressed,
        &designSurface,
        core::Point(60.0f, 60.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerPressed(pressEvt);

    assert(designSurface.GetCurrentDragMode() == surface::DragMode::Move);
    assert(designSurface.GetSelectionModel().IsSelected(btnUuid));

    // 2. Drag displacement (+40, +50)
    // 2. 拖曳位移 (+40, +50)
    input::PointerEventArgs moveEvt(
        input::StandardEvents::PointerMoved,
        &designSurface,
        core::Point(100.0f, 110.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerMoved(moveEvt);

    [[maybe_unused]] const core::Rect movedBounds = designSurface.GetNodeBounds(btnUuid);
    assert(movedBounds.x == 90.0f);
    assert(movedBounds.y == 100.0f);

    // 3. Release pointer to commit drag
    // 3. 釋放滑鼠完成拖曳
    input::PointerEventArgs releaseEvt(
        input::StandardEvents::PointerReleased,
        &designSurface,
        core::Point(100.0f, 110.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerReleased(releaseEvt);
    assert(designSurface.GetCurrentDragMode() == surface::DragMode::None);

    // 4. Verify Undo reverts to original position
    // 4. 驗證 Undo 回溯原始位置
    assert(designSurface.Undo() == true);
    designer::WidgetNode* const btnNode = doc.FindByUuid(btnUuid);
    assert(btnNode != nullptr);
    [[maybe_unused]] const auto leftVal = btnNode->GetAttachedProperty("Canvas.Left");
    assert(leftVal.has_value() && leftVal->Is<double>());
    assert(leftVal->Get<double>().value() == 50.0);

    // 5. Verify Redo reapplies new position
    // 5. 驗證 Redo 重做
    assert(designSurface.Redo() == true);
    [[maybe_unused]] const auto redoneLeft = btnNode->GetAttachedProperty("Canvas.Left");
    assert(redoneLeft.has_value() && redoneLeft->Is<double>());
    assert(redoneLeft->Get<double>().value() == 90.0);

    compat::println("  [PASS] DesignSurface drag and drop with full Undo/Redo verified.");
}

/// <summary>
/// 5. Verifies 8-handle resizing updates control width/height in AST.
/// 5. 驗證八向調整手柄縮放正確更新 AST 寬高。
/// </summary>
static auto TestDesignSurfaceResizeHandle() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 5] DesignSurface 8-Handle Resizing...");

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myButton");
    btn->SetProperty("Width", 100.0);
    btn->SetProperty("Height", 50.0);
    btn->SetAttachedProperty("Canvas.Left", 100.0);
    btn->SetAttachedProperty("Canvas.Top", 100.0);
    const std::string btnUuid = btn->GetUuid();

    [[maybe_unused]] const auto addRes = rootCanvas->AddChild(std::move(btn));
    assert(addRes.has_value());
    doc.SetRoot(std::move(rootCanvas));

    designer::CommandHistoryManager history;
    surface::DesignSurface designSurface(&doc, &history);
    designSurface.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
    designSurface.SetNodeBounds(btnUuid, core::Rect(100.0f, 100.0f, 100.0f, 50.0f));

    // Select widget first
    // 先選取該元件
    designSurface.GetSelectionModel().SetSelection(btnUuid);

    // Press BottomRight handle at (200, 150)
    // 點擊右下角 (BottomRight) 控制點 (200, 150)
    input::PointerEventArgs pressEvt(
        input::StandardEvents::PointerPressed,
        &designSurface,
        core::Point(200.0f, 150.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerPressed(pressEvt);

    assert(designSurface.GetCurrentDragMode() == surface::DragMode::Resize);
    assert(designSurface.GetActiveHandle() == surface::HandleType::BottomRight);

    // Drag to expand (+50, +30) -> new size (150, 80)
    // 拖曳向右下擴展 (+50, +30) -> 新尺寸應為 (150, 80)
    input::PointerEventArgs moveEvt(
        input::StandardEvents::PointerMoved,
        &designSurface,
        core::Point(250.0f, 180.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerMoved(moveEvt);

    [[maybe_unused]] const core::Rect resized = designSurface.GetNodeBounds(btnUuid);
    assert(resized.width == 150.0f);
    assert(resized.height == 80.0f);

    // Release handle
    // 釋放
    input::PointerEventArgs releaseEvt(
        input::StandardEvents::PointerReleased,
        &designSurface,
        core::Point(250.0f, 180.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerReleased(releaseEvt);
    assert(designSurface.GetCurrentDragMode() == surface::DragMode::None);

    compat::println("  [PASS] 8-Handle resizing correctly updates width/height in AST.");
}

/// <summary>
/// 6. Verifies rubber-band box selection and DeleteSelected with subtree Undo.
/// 6. 驗證橡皮筋框選與 DeleteSelected 批次刪除及 Undo 復原。
/// </summary>
static auto TestRubberBandAndDeleteSelected() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 6] Rubber-band Box Selection & DeleteSelected...");

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");

    auto btn1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    const std::string id1 = btn1->GetUuid();
    auto btn2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn2");
    const std::string id2 = btn2->GetUuid();

    [[maybe_unused]] const auto r1 = rootCanvas->AddChild(std::move(btn1));
    assert(r1.has_value());
    [[maybe_unused]] const auto r2 = rootCanvas->AddChild(std::move(btn2));
    assert(r2.has_value());
    doc.SetRoot(std::move(rootCanvas));

    designer::CommandHistoryManager history;
    surface::DesignSurface designSurface(&doc, &history);
    designSurface.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
    designSurface.SetNodeBounds(id1, core::Rect(100.0f, 100.0f, 80.0f, 30.0f));
    designSurface.SetNodeBounds(id2, core::Rect(200.0f, 100.0f, 80.0f, 30.0f));

    // Box-select enclosing both buttons: (50, 50) -> (300, 200)
    // 框選涵蓋兩個按鈕之矩形 (50, 50) -> (300, 200)
    input::PointerEventArgs pressEvt(
        input::StandardEvents::PointerPressed,
        &designSurface,
        core::Point(50.0f, 50.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerPressed(pressEvt);
    assert(designSurface.GetCurrentDragMode() == surface::DragMode::RubberBand);

    input::PointerEventArgs moveEvt(
        input::StandardEvents::PointerMoved,
        &designSurface,
        core::Point(300.0f, 200.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerMoved(moveEvt);

    assert(designSurface.GetSelectionModel().IsSelected(id1));
    assert(designSurface.GetSelectionModel().IsSelected(id2));
    assert(designSurface.GetSelectionModel().GetSelectionCount() == 2);

    input::PointerEventArgs releaseEvt(
        input::StandardEvents::PointerReleased,
        &designSurface,
        core::Point(300.0f, 200.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerReleased(releaseEvt);

    // Delete selected widgets
    // 刪除選取之元件
    assert(designSurface.DeleteSelected() == true);
    assert(doc.FindByUuid(id1) == nullptr);
    assert(doc.FindByUuid(id2) == nullptr);
    assert(designSurface.GetSelectionModel().GetSelectionCount() == 0);

    // Undo deletions
    // 撤銷刪除 (Undo)
    assert(designSurface.Undo() == true); // Restore second / 還原第二個
    assert(designSurface.Undo() == true); // Restore first / 還原第一個
    assert(doc.FindByUuid(id1) != nullptr);
    assert(doc.FindByUuid(id2) != nullptr);

    compat::println("  [PASS] Rubber-band selection & DeleteSelected with subtree Undo verified.");
}

/// <summary>
/// 7. Verifies design surface viewport scrolling, clamping, wheel events, and AddNewWidget typography defaults.
/// 7. 驗證畫布視口滾動、夾擠、滾輪事件與新增元件預設字型外觀屬性。
/// </summary>
static auto TestDesignSurfaceViewportScrolling() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 7] Design Surface Viewport Scrolling & Typography Initialization...");

    designer::FormDocumentNode doc;
    doc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas"));
    designer::CommandHistoryManager history;
    surface::DesignSurface designSurface(&doc, &history);
    designSurface.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);

    // 1. Default scroll offset is (0, 0)
    // 1. 預設滾動偏移量為 (0, 0)
    [[maybe_unused]] const core::Point offset = designSurface.GetScrollOffset();
    assert(offset.x == 0.0f);
    assert(offset.y == 0.0f);

    // 2. Default content extent covers FormSettings (800, 600)
    // 2. 預設內容尺寸至少涵蓋 FormSettings (800, 600)
    [[maybe_unused]] const core::Size extent = designSurface.GetContentExtent();
    assert(extent.width >= 800.0f);
    assert(extent.height >= 600.0f);

    // 3. Add widget outside initial bounds to expand content extent
    // 3. 新增越界元件以擴充內容尺寸
    const std::string btnId = designSurface.AddNewWidget(designer::NodeType::Button, core::Point(1200.0f, 900.0f));
    assert(!btnId.empty());

    [[maybe_unused]] const core::Size extentAfter = designSurface.GetContentExtent();
    assert(extentAfter.width >= 1320.0f);
    assert(extentAfter.height >= 932.0f);

    // 4. Verify AddNewWidget default Typography and appearance properties
    // 4. 驗證 AddNewWidget 預設 Typography 與外觀屬性
    [[maybe_unused]] designer::WidgetNode* const btnNode = doc.FindByUuid(btnId);
    assert(btnNode != nullptr);
    assert(btnNode->GetProperty("FontSize").has_value());
    assert(btnNode->GetProperty("FontSize")->Get<double>().value() == 13.0);
    assert(btnNode->GetProperty("FontFamily").has_value());
    assert(btnNode->GetProperty("FontFamily")->Get<std::string>().value() == "Segoe UI");
    assert(btnNode->GetProperty("FontWeight").has_value());
    assert(btnNode->GetProperty("FontWeight")->Get<std::int32_t>().value() == 400);
    assert(btnNode->GetProperty("Visibility").has_value());
    assert(btnNode->GetProperty("Visibility")->Get<layout::Visibility>().value() == layout::Visibility::Visible);

    // 5. Set scroll offset and verify negative clamping
    // 5. 設定滾動偏移量並驗證 clamping
    designSurface.SetScrollOffset(120.0f, 80.0f);
    assert(designSurface.GetScrollOffset().x == 120.0f);
    assert(designSurface.GetScrollOffset().y == 80.0f);

    // Negative values clamp to 0
    // 負數邊界 clamp 至 0
    designSurface.SetScrollOffset(-50.0f, -30.0f);
    assert(designSurface.GetScrollOffset().x == 0.0f);
    assert(designSurface.GetScrollOffset().y == 0.0f);

    // 6. Simulate PointerWheel scroll events
    // 6. 模擬滾輪事件 (PointerWheel)
    input::PointerEventArgs wheelDown(
        input::StandardEvents::PointerWheel,
        &designSurface,
        core::Point(200.0f, 200.0f),
        pal::RawMouseButton::None,
        pal::KeyModifiers::None,
        0,    // clickCount
        0,    // wheelDeltaX
        -120  // wheelDeltaY: scroll down / 往下滾
    );
    designSurface.OnPointerWheel(wheelDown);
    assert(designSurface.GetScrollOffset().y > 0.0f);

    [[maybe_unused]] const float scrolledY = designSurface.GetScrollOffset().y;

    // Shift + wheel scrolls horizontally without changing Y
    // Shift 鍵橫向滾輪
    input::PointerEventArgs wheelShift(
        input::StandardEvents::PointerWheel,
        &designSurface,
        core::Point(200.0f, 200.0f),
        pal::RawMouseButton::None,
        pal::KeyModifiers::Shift,
        0,    // clickCount
        0,    // wheelDeltaX
        -120  // wheelDeltaY
    );
    designSurface.OnPointerWheel(wheelShift);
    assert(designSurface.GetScrollOffset().x > 0.0f);
    assert(designSurface.GetScrollOffset().y == scrolledY);

    compat::println("  [PASS] Viewport scrolling and typography defaults verified.");
}

/// <summary>
/// 8. Verifies manual handle resizing automatically clears AutoSize (false) with full Undo/Redo support.
/// 8. 驗證使用者於畫布上拖曳手柄改變控制項尺寸時，自動解除 AutoSize (設為 false) 並支援完整 Undo/Redo。
/// </summary>
static auto TestDesignSurfaceResizeResetsAutoSize() -> void {
    namespace core = cppui::core;
    namespace input = cppui::input;
    namespace pal = cppui::pal;
    namespace designer = cppui::designer;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 8] DesignSurface Resize Handle Automatically Clears AutoSize...");

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myButton");
    btn->SetProperty("Width", designer::PropertyValue(100.0));
    btn->SetProperty("Height", designer::PropertyValue(50.0));
    btn->SetProperty("AutoSize", designer::PropertyValue(true));
    btn->SetAttachedProperty("Canvas.Left", designer::PropertyValue(100.0));
    btn->SetAttachedProperty("Canvas.Top", designer::PropertyValue(100.0));
    const std::string btnUuid = btn->GetUuid();

    [[maybe_unused]] const auto addRes = rootCanvas->AddChild(std::move(btn));
    assert(addRes.has_value());
    doc.SetRoot(std::move(rootCanvas));

    designer::CommandHistoryManager history;
    surface::DesignSurface designSurface(&doc, &history);
    designSurface.SetBounds(0.0f, 0.0f, 800.0f, 600.0f);
    designSurface.SetNodeBounds(btnUuid, core::Rect(100.0f, 100.0f, 100.0f, 50.0f));

    // Select widget
    // 選取元件
    designSurface.GetSelectionModel().SetSelection(btnUuid);

    // Press BottomRight handle at (200, 150)
    // 點擊右下角 (BottomRight) 控制點 (200, 150)
    input::PointerEventArgs pressEvt(
        input::StandardEvents::PointerPressed,
        &designSurface,
        core::Point(200.0f, 150.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerPressed(pressEvt);
    assert(designSurface.GetCurrentDragMode() == surface::DragMode::Resize);

    // Drag to expand (+60, +40) -> new size (160, 90)
    // 拖曳向右下擴展 (+60, +40) -> 新尺寸 (160, 90)
    input::PointerEventArgs moveEvt(
        input::StandardEvents::PointerMoved,
        &designSurface,
        core::Point(260.0f, 190.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerMoved(moveEvt);

    // Release handle to commit resize
    // 釋放手柄以提交尺寸變更
    input::PointerEventArgs releaseEvt(
        input::StandardEvents::PointerReleased,
        &designSurface,
        core::Point(260.0f, 190.0f),
        pal::RawMouseButton::Left
    );
    designSurface.OnPointerReleased(releaseEvt);
    assert(designSurface.GetCurrentDragMode() == surface::DragMode::None);

    designer::WidgetNode* const btnNode = doc.FindByUuid(btnUuid);
    assert(btnNode != nullptr);

    // Verify new size and AutoSize automatically reset to false
    // 驗證尺寸變更且 AutoSize 自動變更為 false
    assert(btnNode->GetProperty("Width")->Get<double>().value() == 160.0);
    assert(btnNode->GetProperty("Height")->Get<double>().value() == 90.0);
    [[maybe_unused]] const auto autoSizeProp = btnNode->GetProperty("AutoSize");
    assert(autoSizeProp.has_value());
    assert(autoSizeProp->Is<bool>());
    assert(autoSizeProp->Get<bool>().value_or(true) == false);

    // Verify Undo restores AutoSize=true and size 100x50
    // 驗證 Undo：AutoSize 復原為 true，尺寸復原為 100x50
    assert(designSurface.Undo() == true);
    assert(btnNode->GetProperty("Width")->Get<double>().value() == 100.0);
    assert(btnNode->GetProperty("Height")->Get<double>().value() == 50.0);
    assert(btnNode->GetProperty("AutoSize")->Get<bool>().value_or(false) == true);

    // Verify Redo reapplies size 160x90 and AutoSize=false
    // 驗證 Redo：再次套用尺寸並重設 AutoSize 為 false
    assert(designSurface.Redo() == true);
    assert(btnNode->GetProperty("Width")->Get<double>().value() == 160.0);
    assert(btnNode->GetProperty("Height")->Get<double>().value() == 90.0);
    assert(btnNode->GetProperty("AutoSize")->Get<bool>().value_or(true) == false);

    compat::println("  [PASS] Handle resize automatically clears AutoSize with Undo/Redo verified.");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI Designer Phase 3] Design Surface Tests");
    compat::println("=================================================");

    TestSelectionModel();
    TestDesignerHitTest();
    TestSnapEngine();
    TestDesignSurfacePointerDragAndUndo();
    TestDesignSurfaceResizeHandle();
    TestRubberBandAndDeleteSelected();
    TestDesignSurfaceViewportScrolling();
    TestDesignSurfaceResizeResetsAutoSize();

    compat::println("=================================================");
    compat::println(" All 8 Design Surface Test Suites Passed!");
    compat::println("=================================================");

    return 0;
}
