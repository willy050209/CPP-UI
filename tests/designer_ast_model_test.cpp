// filepath: tests/designer_ast_model_test.cpp
/**
 * @file designer_ast_model_test.cpp
 * @brief Unit tests for Designer AST node model, container cardinality constraints,
 *        reparent cycle detection, and identifier validation.
 *        Designer AST 節點模型、容器約束、循環引用與命名驗證單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

namespace {

/// <summary>
/// Verifies creation and initial state of all supported Designer NodeType variants.
/// 驗證所有 Designer 節點型別建立與初始命名、UUID 狀態。
/// </summary>
static auto TestAllNodeTypesCreationAndNaming() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestAllNodeTypesCreationAndNaming ---");

    const designer::NodeType allTypes[] = {
        designer::NodeType::Canvas, designer::NodeType::StackPanel, designer::NodeType::VirtualizingStackPanel,
        designer::NodeType::Grid, designer::NodeType::Border, designer::NodeType::ContentControl,
        designer::NodeType::ScrollViewer, designer::NodeType::Popup, designer::NodeType::TreeView,
        designer::NodeType::ContextMenu, designer::NodeType::MenuItem, designer::NodeType::Button,
        designer::NodeType::CheckBox, designer::NodeType::ComboBox, designer::NodeType::DataGrid,
        designer::NodeType::Label, designer::NodeType::ListBox, designer::NodeType::PictureBox,
        designer::NodeType::ProgressBar, designer::NodeType::RadioButton, designer::NodeType::Separator,
        designer::NodeType::Slider, designer::NodeType::TextBlock, designer::NodeType::TextBox,
        designer::NodeType::SerialPort, designer::NodeType::BluetoothPort
    };

    for (const designer::NodeType t : allTypes) {
        const designer::WidgetNode node(t, "testNode");
        assert(node.GetType() == t);
        assert(node.GetName() == "testNode");
        assert(!node.GetUuid().empty());
        assert(node.GetChildCount() == 0);
        assert(node.GetParent() == nullptr);
    }
}

/// <summary>
/// Verifies Leaf container cardinality rejects child insertion.
/// 驗證葉節點 (Leaf) 容器基數約束拒絕插入子節點。
/// </summary>
static auto TestContainerCardinalityLeaf() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestContainerCardinalityLeaf ---");

    designer::WidgetNode button(designer::NodeType::Button, "btn");
    assert(button.GetCategory() == designer::ContainerCategory::Leaf);

    auto child = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBlock, "txt");
    [[maybe_unused]] const auto res = button.AddChild(std::move(child));
    assert(!res.has_value());
    assert(res.error().code == designer::DesignerErrorCode::InvalidChildType);
    assert(button.GetChildCount() == 0);
}

/// <summary>
/// Verifies SingleChild container cardinality allows at most one child.
/// 驗證單一子節點 (SingleChild) 容器基數約束僅允許一個子節點。
/// </summary>
static auto TestContainerCardinalitySingleChild() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestContainerCardinalitySingleChild ---");

    designer::WidgetNode border(designer::NodeType::Border, "border1");
    assert(border.GetCategory() == designer::ContainerCategory::SingleChild);

    auto child1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    [[maybe_unused]] const auto res1 = border.AddChild(std::move(child1));
    assert(res1.has_value());
    assert(border.GetChildCount() == 1);

    auto child2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn2");
    [[maybe_unused]] const auto res2 = border.AddChild(std::move(child2));
    assert(!res2.has_value());
    assert(res2.error().code == designer::DesignerErrorCode::ContainerFull);
    assert(border.GetChildCount() == 1);
}

/// <summary>
/// Verifies Hierarchical container cardinality restricts permitted child types.
/// 驗證階層式 (Hierarchical) 容器約束僅允許特定子節點型別。
/// </summary>
static auto TestContainerCardinalityHierarchical() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestContainerCardinalityHierarchical ---");

    designer::WidgetNode menu(designer::NodeType::ContextMenu, "ctxMenu");
    assert(menu.GetCategory() == designer::ContainerCategory::Hierarchical);

    // ContextMenu rejects Button as a child node
    // ContextMenu 拒絕 Button 作為子節點
    auto invalidChild = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn");
    [[maybe_unused]] const auto resInvalid = menu.AddChild(std::move(invalidChild));
    assert(!resInvalid.has_value());
    assert(resInvalid.error().code == designer::DesignerErrorCode::InvalidChildType);

    // ContextMenu accepts MenuItem and Separator
    // ContextMenu 接受 MenuItem 與 Separator
    auto item = std::make_unique<designer::WidgetNode>(designer::NodeType::MenuItem, "item1");
    auto sep = std::make_unique<designer::WidgetNode>(designer::NodeType::Separator, "sep1");
    assert(menu.AddChild(std::move(item)).has_value());
    assert(menu.AddChild(std::move(sep)).has_value());
    assert(menu.GetChildCount() == 2);
}

/// <summary>
/// Verifies reparent cycle detection prevents ancestor-into-descendant cycles.
/// 驗證重設父節點循環偵測可攔截祖先掛入子孫與自我迴圈。
/// </summary>
static auto TestReparentCycleDetection() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestReparentCycleDetection ---");

    // Build hierarchy: grid -> stack -> border -> button
    // 構建階層樹: grid -> stack -> border -> button
    auto grid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "grid");
    auto stack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "stack");
    auto border = std::make_unique<designer::WidgetNode>(designer::NodeType::Border, "border");
    auto button = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button");

    designer::WidgetNode* const stackPtr = stack.get();
    designer::WidgetNode* const borderPtr = border.get();
    designer::WidgetNode* const btnPtr = button.get();

    assert(border->AddChild(std::move(button)).has_value());
    assert(stack->AddChild(std::move(border)).has_value());
    assert(grid->AddChild(std::move(stack)).has_value());

    // 1. Moving ancestor grid into its descendant border must be rejected
    // 1. 嘗試將祖先 grid 搬移至其子孫 border 中，應被攔截
    [[maybe_unused]] const auto cycle1 = designer::CardinalityValidator::CheckCycle(*borderPtr, *grid);
    assert(!cycle1.has_value());
    assert(cycle1.error().code == designer::DesignerErrorCode::CyclicHierarchy);

    // 2. Moving ancestor stack into button must be rejected
    // 2. 嘗試將祖先 stack 搬移至 button 中，應被攔截
    [[maybe_unused]] const auto cycle2 = designer::CardinalityValidator::CheckCycle(*btnPtr, *stackPtr);
    assert(!cycle2.has_value());
    assert(cycle2.error().code == designer::DesignerErrorCode::CyclicHierarchy);

    // 3. Node cannot be reparented into itself
    // 3. 自身不能掛入自身
    [[maybe_unused]] const auto cycleSelf = designer::CardinalityValidator::CheckCycle(*grid, *grid);
    assert(!cycleSelf.has_value());
    assert(cycleSelf.error().code == designer::DesignerErrorCode::CyclicHierarchy);

    // 4. Valid move (e.g., moving button directly under grid)
    // 4. 合法搬移 (例如將 button 搬移至 grid 直屬)
    [[maybe_unused]] const auto validMove = designer::CardinalityValidator::CheckCycle(*grid, *btnPtr);
    assert(validMove.has_value());
}

/// <summary>
/// Verifies identifier syntax validation, keyword/framework collisions, and unique naming.
/// 驗證 C++ 識別字語法、關鍵字/框架成員衝突檢查與唯一自動命名。
/// </summary>
static auto TestIdentifierValidator() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestIdentifierValidator ---");

    // 1. Valid identifiers
    // 1. 合法名稱
    assert(designer::IdentifierValidator::ValidateIdentifier("submitButton").has_value());
    assert(designer::IdentifierValidator::ValidateIdentifier("btn_1").has_value());
    assert(designer::IdentifierValidator::ValidateIdentifier("_privateLabel").has_value());

    // 2. Invalid syntax
    // 2. 非法語法
    assert(!designer::IdentifierValidator::ValidateIdentifier("").has_value());
    assert(!designer::IdentifierValidator::ValidateIdentifier("1button").has_value());
    assert(!designer::IdentifierValidator::ValidateIdentifier("my-button").has_value());
    assert(!designer::IdentifierValidator::ValidateIdentifier("my button").has_value());

    // 3. C++ keyword collisions
    // 3. C++ 關鍵字衝突
    [[maybe_unused]] const auto kwRes = designer::IdentifierValidator::ValidateIdentifier("class");
    assert(!kwRes.has_value());
    assert(kwRes.error().code == designer::DesignerErrorCode::ReservedKeywordCollision);

    [[maybe_unused]] const auto intRes = designer::IdentifierValidator::ValidateIdentifier("int");
    assert(!intRes.has_value());
    assert(intRes.error().code == designer::DesignerErrorCode::ReservedKeywordCollision);

    // 4. CPPUI framework member collisions
    // 4. CppUI 框架成員衝突
    [[maybe_unused]] const auto memRes = designer::IdentifierValidator::ValidateIdentifier("SetTitle");
    assert(!memRes.has_value());
    assert(memRes.error().code == designer::DesignerErrorCode::FrameworkMemberCollision);

    // 5. Document uniqueness and auto-numbered disambiguation
    // 5. 文件唯一性與自動編號消歧義
    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "grid1");
    auto btn1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button1");
    assert(rootGrid->AddChild(std::move(btn1)).has_value());
    doc.SetRoot(std::move(rootGrid));

    assert(!designer::IdentifierValidator::IsUniqueInDocument(doc, "button1"));
    assert(designer::IdentifierValidator::IsUniqueInDocument(doc, "button2"));

    [[maybe_unused]] const std::string genName = designer::IdentifierValidator::GenerateUniqueName(doc, designer::NodeType::Button);
    assert(genName == "button2");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==================================================");
    compat::println("Starting designer_ast_model_test...");
    compat::println("==================================================");

    TestAllNodeTypesCreationAndNaming();
    TestContainerCardinalityLeaf();
    TestContainerCardinalitySingleChild();
    TestContainerCardinalityHierarchical();
    TestReparentCycleDetection();
    TestIdentifierValidator();

    compat::println("All designer_ast_model_test passed successfully!");
    return 0;
}
