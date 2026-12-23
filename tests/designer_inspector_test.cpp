// filepath: tests/designer_inspector_test.cpp
/**
 * @file designer_inspector_test.cpp
 * @brief Unit and safety tests for CPPUI Designer Phase 4 Property & Event Inspector
 *        covering inheritance metadata, multi-selection intersection, context-aware attached
 *        properties, property editors, input validation, event binding, and AutoSize metadata.
 *        CPPUI Designer 階段 4 屬性與事件檢查器 (Property & Event Inspector) 單元與安全性測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/controls/Button.hpp"
#include "ui/layout/Border.hpp"
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

namespace {

/// <summary>
/// 1. Verifies inheritance chain property aggregation and event descriptor registration.
/// 1. 驗證繼承鏈屬性聚合檢查與事件描述項註冊。
/// </summary>
static auto TestInheritanceMetadataRegistry() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    compat::println("[Test 1] Inheritance Chain Aggregation & Event Descriptors...");

    // 1. Button inheritance chain property aggregation (Visual -> UIElement -> Control -> ContentControl -> Button)
    // 1. Button 繼承鏈屬性聚合檢查 (Visual -> UIElement -> Control -> ContentControl -> Button)
    const auto& btnProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::Button);
    assert(!btnProps.empty());

    bool hasOpacity = false;
    bool hasWidth = false;
    bool hasMargin = false;
    bool hasBackground = false;
    bool hasFontSize = false;
    bool hasContent = false;

    for (const auto& p : btnProps) {
        if (p.name == "Opacity") hasOpacity = true;
        if (p.name == "Width") hasWidth = true;
        if (p.name == "Margin") hasMargin = true;
        if (p.name == "Background") hasBackground = true;
        if (p.name == "FontSize") hasFontSize = true;
        if (p.name == "Content") hasContent = true;
    }

    assert(hasOpacity);    // Visual
    assert(hasWidth);      // UIElement
    assert(hasMargin);     // UIElement
    assert(hasBackground); // Control
    assert(hasFontSize);   // Control
    assert(hasContent);    // ContentControl

    // 2. Event descriptor verification
    // 2. 事件描述項檢查
    const auto& btnEvents = inspector::InheritanceMetadataRegistry::GetEventDescriptorsForType(designer::NodeType::Button);
    assert(!btnEvents.empty());

    bool hasClick = false;
    bool hasCommand = false;
    bool hasPointerPressed = false;

    for (const auto& ev : btnEvents) {
        if (ev.eventName == "Click") hasClick = true;
        if (ev.eventName == "Command") hasCommand = true;
        if (ev.eventName == "PointerPressed") hasPointerPressed = true;
    }

    assert(hasClick);
    assert(hasCommand);
    assert(hasPointerPressed);

    // 3. TextBox-specific properties and events
    // 3. TextBox 特有屬性與事件
    const auto& tbProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::TextBox);
    bool hasPlaceholder = false;
    bool hasIsReadOnly = false;
    for (const auto& p : tbProps) {
        if (p.name == "Placeholder") hasPlaceholder = true;
        if (p.name == "IsReadOnly") hasIsReadOnly = true;
    }
    assert(hasPlaceholder);
    assert(hasIsReadOnly);

    const auto& tbEvents = inspector::InheritanceMetadataRegistry::GetEventDescriptorsForType(designer::NodeType::TextBox);
    bool hasTextChanged = false;
    for (const auto& ev : tbEvents) {
        if (ev.eventName == "TextChanged") hasTextChanged = true;
    }
    assert(hasTextChanged);

    compat::println("  [PASS] Inheritance chain aggregation & event descriptors verified.");
}

/// <summary>
/// 2. Verifies multi-selection property intersection and Mixed value placeholder formatting.
/// 2. 驗證多選屬性交集與差異值佔位顯示 (&lt;Multiple Values&gt;)。
/// </summary>
static auto TestMultiSelectionIntersectionAndMixed() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 2] Multi-Selection Intersection & Mixed Value Placeholder...");

    designer::FormDocumentNode doc;
    auto rootPanel = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btnNode = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myButton");
    auto txtNode = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "myTextBox");

    const std::string btnUuid = btnNode->GetUuid();
    const std::string txtUuid = txtNode->GetUuid();

    // Set same-named property with different values
    // 設定初始屬性 (同名屬性但數值不同)
    btnNode->SetProperty("Width", designer::PropertyValue(120.0));
    txtNode->SetProperty("Width", designer::PropertyValue(240.0));

    // Set same-named property with identical values
    // 設定同名且同值屬性
    btnNode->SetProperty("IsEnabled", designer::PropertyValue(true));
    txtNode->SetProperty("IsEnabled", designer::PropertyValue(true));

    assert(rootPanel->AddChild(std::move(btnNode)).has_value());
    assert(rootPanel->AddChild(std::move(txtNode)).has_value());
    doc.SetRoot(std::move(rootPanel));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    // 1. Single-select Button
    // 1. 單選 Button
    sm.SetSelection(btnUuid);
    [[maybe_unused]] const auto singleProps = inspectorPanel.GetInspectedProperties();
    [[maybe_unused]] const auto widthProp = inspectorPanel.FindProperty("Width");
    assert(widthProp.has_value());
    assert(widthProp->valueState == inspector::MultiValueState::SingleValue);
    assert(widthProp->currentValue.Get<double>().value() == 120.0);
    assert(!widthProp->IsMixed());

    // 2. Multi-select Button + TextBox
    // 2. 多選 Button + TextBox
    sm.AddToSelection(txtUuid);
    assert(sm.GetSelectionCount() == 2);

    const auto multiProps = inspectorPanel.GetInspectedProperties();

    // Check intersection membership
    // 檢查交集屬性存在性
    bool hasWidth = false;
    bool hasIsEnabled = false;
    bool hasContent = false;     // Button-only; must not appear in intersection / Button 專有，不應出現在交集中
    bool hasPlaceholder = false; // TextBox-only; must not appear in intersection / TextBox 專有，不應出現在交集中

    for (const auto& p : multiProps) {
        if (p.name == "Width") {
            hasWidth = true;
            assert(p.IsMixed());
            assert(p.valueState == inspector::MultiValueState::Mixed);
            assert(inspector::PropertyEditorModel::FormatDisplayString(p.currentValue, p.IsMixed()) == "<Multiple Values>");
        }
        if (p.name == "IsEnabled") {
            hasIsEnabled = true;
            assert(!p.IsMixed());
            assert(p.valueState == inspector::MultiValueState::SingleValue);
            assert(p.currentValue.Get<bool>().value() == true);
        }
        if (p.name == "Content") hasContent = true;
        if (p.name == "Placeholder") hasPlaceholder = true;
    }

    assert(hasWidth);
    assert(hasIsEnabled);
    assert(!hasContent);
    assert(!hasPlaceholder);

    compat::println("  [PASS] Multi-selection intersection & mixed placeholder verified.");
}

/// <summary>
/// 3. Verifies context-aware attached properties for Canvas and Grid parent containers.
/// 3. 驗證依父容器動態感知之附加屬性 (Canvas 與 Grid)。
/// </summary>
static auto TestContextAwareAttachedProperties() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 3] Context-Aware Attached Properties (Canvas vs Grid vs None)...");

    // 1. Canvas child attached properties
    // 1. Canvas 容器子節點動態感知
    const auto canvasAttached = inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(designer::NodeType::Canvas);
    bool hasCanvasLeft = false;
    bool hasCanvasTop = false;
    bool hasToolTip = false;
    for (const auto& ap : canvasAttached) {
        if (ap.name == "Canvas.Left") hasCanvasLeft = true;
        if (ap.name == "Canvas.Top") hasCanvasTop = true;
        if (ap.name == "ToolTip.Text") hasToolTip = true;
    }
    assert(hasCanvasLeft);
    assert(hasCanvasTop);
    assert(hasToolTip);

    // 2. Grid child attached properties
    // 2. Grid 容器子節點動態感知
    const auto gridAttached = inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(designer::NodeType::Grid);
    bool hasGridRow = false;
    bool hasGridColumn = false;
    bool hasGridRowSpan = false;
    bool hasGridColumnSpan = false;
    for (const auto& ap : gridAttached) {
        if (ap.name == "Grid.Row") hasGridRow = true;
        if (ap.name == "Grid.Column") hasGridColumn = true;
        if (ap.name == "Grid.RowSpan") hasGridRowSpan = true;
        if (ap.name == "Grid.ColumnSpan") hasGridColumnSpan = true;
    }
    assert(hasGridRow);
    assert(hasGridColumn);
    assert(hasGridRowSpan);
    assert(hasGridColumnSpan);

    // 3. Test attaching and mutating through InspectorPanel
    // 3. 透過 InspectorPanel 測試實際掛載與修改
    designer::FormDocumentNode doc;
    auto canvasRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "canvas1");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    const std::string btnUuid = btn->GetUuid();

    assert(canvasRoot->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(canvasRoot));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    sm.SetSelection(btnUuid);
    [[maybe_unused]] const auto props = inspectorPanel.GetInspectedProperties();

    [[maybe_unused]] const auto leftProp = inspectorPanel.FindProperty("Canvas.Left");
    assert(leftProp.has_value());
    assert(leftProp->isAttached);

    // Mutate attached property
    // 修改附加屬性
    [[maybe_unused]] const bool ok = inspectorPanel.ChangeAttachedProperty("Canvas.Left", designer::PropertyValue(75.0));
    assert(ok);

    designer::WidgetNode* const foundBtn = doc.FindByUuid(btnUuid);
    assert(foundBtn != nullptr);
    [[maybe_unused]] const auto val = foundBtn->GetAttachedProperty("Canvas.Left");
    assert(val.has_value());
    assert(val->Get<double>().value() == 75.0);

    compat::println("  [PASS] Context-aware attached properties verified.");
}

/// <summary>
/// 4. Verifies specialized PropertyEditorModel parsers and ThemeToken value integration.
/// 4. 驗證專用屬性編輯器解析與主題 Token 整合。
/// </summary>
static auto TestPropertyEditorsAndThemeTokens() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    compat::println("[Test 4] Specialized Property Editors & Theme Token Integration...");

    // 1. Bool parser
    // 1. Bool 編輯器
    [[maybe_unused]] const auto b1 = inspector::PropertyEditorModel::ParseBool("true");
    assert(b1.has_value() && b1->Get<bool>().value() == true);
    [[maybe_unused]] const auto b2 = inspector::PropertyEditorModel::ParseBool("0");
    assert(b2.has_value() && b2->Get<bool>().value() == false);
    [[maybe_unused]] const auto bErr = inspector::PropertyEditorModel::ParseBool("invalid");
    assert(!bErr.has_value());

    // 2. Numeric parser
    // 2. 數值編輯器
    [[maybe_unused]] const auto n1 = inspector::PropertyEditorModel::ParseNumber("128", true);
    assert(n1.has_value() && n1->Get<std::int32_t>().value() == 128);
    [[maybe_unused]] const auto n2 = inspector::PropertyEditorModel::ParseNumber("3.14159", false);
    assert(n2.has_value() && std::abs(n2->Get<double>().value() - 3.14159) < 1e-4);

    // 3. Thickness 1/2/4-component parser
    // 3. Thickness 四欄連動解析
    [[maybe_unused]] const auto th1 = inspector::PropertyEditorModel::ParseThickness("16");
    assert(th1.has_value());
    assert(th1->Get<core::Thickness>().value() == core::Thickness(16.0f, 16.0f, 16.0f, 16.0f));

    [[maybe_unused]] const auto th2 = inspector::PropertyEditorModel::ParseThickness("8, 16");
    assert(th2.has_value());
    assert(th2->Get<core::Thickness>().value() == core::Thickness(8.0f, 16.0f, 8.0f, 16.0f));

    [[maybe_unused]] const auto th4 = inspector::PropertyEditorModel::ParseThickness("1, 2, 3, 4");
    assert(th4.has_value());
    assert(th4->Get<core::Thickness>().value() == core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));

    // 4. Color hex parser
    // 4. Color 十六進位解析
    [[maybe_unused]] const auto col1 = inspector::PropertyEditorModel::ParseColor("#FF5722");
    assert(col1.has_value());
    assert(col1->Get<core::Color>().value() == (core::Color{ 255, 87, 34, 255 }));

    // 5. Enum parser
    // 5. Enum 解析
    [[maybe_unused]] const auto align = inspector::PropertyEditorModel::ParseEnum("HorizontalAlignment", "Center");
    assert(align.has_value());
    assert(align->Get<layout::HorizontalAlignment>().value() == layout::HorizontalAlignment::Center);

    // 6. ThemeToken integration
    // 6. ThemeToken 整合
    [[maybe_unused]] const auto tokenVal = inspector::PropertyEditorModel::CreateThemeTokenValue(
        designer::ThemeTokenType::Color, "accentPrimary"
    );
    assert(tokenVal.Is<designer::ThemeTokenRef>());
    assert(tokenVal.Get<designer::ThemeTokenRef>().value().tokenName == "accentPrimary");
    assert(inspector::PropertyEditorModel::FormatDisplayString(tokenVal, false) == "@accentPrimary");

    compat::println("  [PASS] Specialized property editors & theme tokens verified.");
}

/// <summary>
/// 5. Verifies PropertyValidators defenses against invalid inputs, NaN/Inf, negative sizes, and bad identifiers.
/// 5. 驗證輸入防禦與極端/非法數值安全檢查。
/// </summary>
static auto TestInputDefenseAndBoundarySafety() -> void {
    namespace inspector = cppui::designer::inspector;
    compat::println("[Test 5] Input Defense & Extreme Value Safety...");

    // 1. Non-numeric string defense
    // 1. 數值非數字字元防禦
    [[maybe_unused]] const auto resNonNum = inspector::PropertyValidators::ValidateDouble("abc");
    assert(!resNonNum.isValid);

    // 2. NaN and Inf boundary defense
    // 2. NaN 與 Inf 邊界防禦
    [[maybe_unused]] const auto resNaN = inspector::PropertyValidators::ValidateDouble("NaN");
    assert(!resNaN.isValid);

    [[maybe_unused]] const auto resInf = inspector::PropertyValidators::ValidateDouble("inf");
    assert(!resInf.isValid);

    [[maybe_unused]] const auto resNegInf = inspector::PropertyValidators::ValidateDouble("-infinity");
    assert(!resNegInf.isValid);

    // 3. Dimension defense (reject negative values)
    // 3. 尺寸維度防禦 (禁止負數)
    [[maybe_unused]] const auto resNegDim = inspector::PropertyValidators::ValidateDimension("-20");
    assert(!resNegDim.isValid);

    [[maybe_unused]] const auto resPosDim = inspector::PropertyValidators::ValidateDimension("320.0");
    assert(resPosDim.isValid);

    // 4. Thickness invalid component count defense
    // 4. Thickness 非法欄位數防禦
    [[maybe_unused]] const auto resThick3 = inspector::PropertyValidators::ValidateThickness("1, 2, 3");
    assert(!resThick3.isValid);

    [[maybe_unused]] const auto resThickNeg = inspector::PropertyValidators::ValidateThickness("10, -5");
    assert(!resThickNeg.isValid);

    // 5. Color hex format defense
    // 5. 色彩十六進位格式防禦
    [[maybe_unused]] const auto resHexInvalid = inspector::PropertyValidators::ValidateColorHex("#ZZ0011");
    assert(!resHexInvalid.isValid);

    [[maybe_unused]] const auto resHexLen = inspector::PropertyValidators::ValidateColorHex("12345");
    assert(!resHexLen.isValid);

    // 6. C++ identifier legality defense (reserved words and invalid characters)
    // 6. C++ 識別字合法性防禦 (保留字與非法字元)
    [[maybe_unused]] const auto resKw = inspector::PropertyValidators::ValidateIdentifier("class");
    assert(!resKw.isValid);

    [[maybe_unused]] const auto resDigitStart = inspector::PropertyValidators::ValidateIdentifier("1button");
    assert(!resDigitStart.isValid);

    [[maybe_unused]] const auto resValidId = inspector::PropertyValidators::ValidateIdentifier("submitButton_1");
    assert(resValidId.isValid);

    compat::println("  [PASS] Input defense & extreme value safety verified.");
}

/// <summary>
/// 6. Verifies event handler auto-naming and AST event binding/unbinding via InspectorPanel.
/// 6. 驗證事件自動命名規範與透過 InspectorPanel 綁定/解除綁定 AST 事件。
/// </summary>
static auto TestEventAutoNamingAndAstBinding() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 6] Event Auto-Naming & AST Binding...");

    // 1. Auto-naming convention verification
    // 1. 自動命名常規化測試
    assert(inspector::InheritanceMetadataRegistry::GenerateDefaultHandlerName("submitBtn", "Click") == "OnSubmitBtnClick");
    assert(inspector::InheritanceMetadataRegistry::GenerateDefaultHandlerName("txtInput", "TextChanged") == "OnTxtInputTextChanged");
    assert(inspector::InheritanceMetadataRegistry::GenerateDefaultHandlerName("", "Click") == "OnClick");

    // 2. Auto-bind to AST via Inspector
    // 2. 透過 Inspector 自動綁定至 AST
    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "root");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "saveBtn");
    const std::string btnUuid = btn->GetUuid();

    assert(root->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    sm.SetSelection(btnUuid);
    inspectorPanel.SetCurrentTab(inspector::InspectorTab::Events);

    [[maybe_unused]] const auto events = inspectorPanel.GetInspectedEvents();
    assert(!events.empty());

    // Execute auto-bind
    // 執行自動綁定
    [[maybe_unused]] const std::string handler = inspectorPanel.AutoBindEvent("Click");
    assert(handler == "OnSaveBtnClick");

    // Verify AST mutation
    // 驗證 AST 寫入
    designer::WidgetNode* const foundBtn = doc.FindByUuid(btnUuid);
    assert(foundBtn != nullptr);
    const auto& bindings = foundBtn->GetEventBindings();
    assert(bindings.size() == 1);
    assert(bindings[0].eventName == "Click");
    assert(bindings[0].handlerName == "OnSaveBtnClick");

    // Verify unbind
    // 驗證解除綁定
    [[maybe_unused]] const bool unbindOk = inspectorPanel.UnbindEvent("Click");
    assert(unbindOk);
    assert(foundBtn->GetEventBindings().empty());

    compat::println("  [PASS] Event auto-naming & AST binding verified.");
}

/// <summary>
/// 7. Verifies multi-selection batch MacroCommand Undo/Redo atomicity.
/// 7. 驗證多選批次 MacroCommand Undo/Redo 原子操作。
/// </summary>
static auto TestBatchMacroCommandUndoRedo() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 7] Multi-Selection Batch MacroCommand Undo/Redo...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "root");
    auto btn1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    auto btn2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn2");

    const std::string uuid1 = btn1->GetUuid();
    const std::string uuid2 = btn2->GetUuid();

    btn1->SetProperty("Width", designer::PropertyValue(100.0));
    btn2->SetProperty("Width", designer::PropertyValue(100.0));

    assert(root->AddChild(std::move(btn1)).has_value());
    assert(root->AddChild(std::move(btn2)).has_value());
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    // Multi-select two buttons
    // 多選兩個按鈕
    sm.SetSelection(uuid1);
    sm.AddToSelection(uuid2);
    assert(sm.GetSelectionCount() == 2);

    // Batch modify property
    // 批次修改屬性
    [[maybe_unused]] const bool ok = inspectorPanel.ChangeProperty("Width", designer::PropertyValue(250.0));
    assert(ok);

    [[maybe_unused]] designer::WidgetNode* const n1 = doc.FindByUuid(uuid1);
    [[maybe_unused]] designer::WidgetNode* const n2 = doc.FindByUuid(uuid2);
    assert(n1->GetProperty("Width")->Get<double>().value() == 250.0);
    assert(n2->GetProperty("Width")->Get<double>().value() == 250.0);

    // Verify single Undo reverts both nodes together
    // 驗證單次 Undo 同時還原兩個節點
    assert(history.CanUndo());
    [[maybe_unused]] const auto undoRes = history.Undo(doc);
    assert(undoRes.has_value());

    assert(n1->GetProperty("Width")->Get<double>().value() == 100.0);
    assert(n2->GetProperty("Width")->Get<double>().value() == 100.0);

    // Verify single Redo re-applies both nodes together
    // 驗證單次 Redo 同時前進兩個節點
    assert(history.CanRedo());
    [[maybe_unused]] const auto redoRes = history.Redo(doc);
    assert(redoRes.has_value());

    assert(n1->GetProperty("Width")->Get<double>().value() == 250.0);
    assert(n2->GetProperty("Width")->Get<double>().value() == 250.0);

    compat::println("  [PASS] Multi-selection batch MacroCommand Undo/Redo verified.");
}

/// <summary>
/// 8. Verifies ResetPropertyToDefault integrity and Undo restoration.
/// 8. 驗證重設為預設值 (Reset to Default) 完整性與 Undo 還原。
/// </summary>
static auto TestResetToDefaultIntegrity() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 8] Reset to Default Integrity...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "root");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "resetBtn");
    const std::string uuid = btn->GetUuid();

    // Override default value
    // 修改預設值
    btn->SetProperty("IsEnabled", designer::PropertyValue(false));

    assert(root->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    sm.SetSelection(uuid);
    [[maybe_unused]] designer::WidgetNode* const node = doc.FindByUuid(uuid);
    assert(node->GetProperty("IsEnabled")->Get<bool>().value() == false);

    // Execute Reset to Default
    // 執行 Reset to Default
    [[maybe_unused]] const bool resetOk = inspectorPanel.ResetPropertyToDefault("IsEnabled");
    assert(resetOk);

    // Default value is true
    // 預設值為 true
    assert(node->GetProperty("IsEnabled")->Get<bool>().value() == true);

    // Undo restores false
    // Undo 復原為 false
    assert(history.CanUndo());
    static_cast<void>(history.Undo(doc));
    assert(node->GetProperty("IsEnabled")->Get<bool>().value() == false);

    compat::println("  [PASS] Reset to Default integrity verified.");
}

/// <summary>
/// 9. Regression tests for Phase 8 defect fixes (hex color parsing, event binding, bool toggling).
/// 9. Phase 8 缺陷修復回歸測試（色彩解析、事件綁定與布林屬性切換）。
/// </summary>
static auto TestDefectFixesRegression() -> void {
    namespace core = cppui::core;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 9] Phase 8 Defect Fixes Regression Tests...");

    // a) Verify Color Property Parsing & Editing
    // a) 驗證色彩屬性解析與編輯
    // 1. Valid hex '#336699'
    const auto c1 = inspector::PropertyEditorModel::ParseColor("#336699");
    assert(c1.has_value());
    [[maybe_unused]] const auto color1 = c1->Get<core::Color>().value();
    assert(color1.r == 0x33);
    assert(color1.g == 0x66);
    assert(color1.b == 0x99);
    assert(color1.a == 255);
    assert(color1 == (core::Color{ 0x33, 0x66, 0x99, 255 }));

    // 2. Valid hex '336699' (without # prefix)
    const auto c2 = inspector::PropertyEditorModel::ParseColor("336699");
    assert(c2.has_value());
    [[maybe_unused]] const auto color2 = c2->Get<core::Color>().value();
    assert(color2.r == 0x33);
    assert(color2.g == 0x66);
    assert(color2.b == 0x99);
    assert(color2.a == 255);
    assert(color2 == (core::Color{ 0x33, 0x66, 0x99, 255 }));

    // 3. Valid hex '#AABBCCDD' (with alpha component)
    const auto c3 = inspector::PropertyEditorModel::ParseColor("#AABBCCDD");
    assert(c3.has_value());
    [[maybe_unused]] const auto color3 = c3->Get<core::Color>().value();
    assert(color3.r == 0xAA);
    assert(color3.g == 0xBB);
    assert(color3.b == 0xCC);
    assert(color3.a == 0xDD);
    assert(color3 == (core::Color{ 0xAA, 0xBB, 0xCC, 0xDD }));

    // 4. Invalid hex strings
    [[maybe_unused]] const auto cInvalid = inspector::PropertyEditorModel::ParseColor("#invalid");
    assert(!cInvalid.has_value());

    [[maybe_unused]] const auto cEmpty = inspector::PropertyEditorModel::ParseColor("");
    assert(!cEmpty.has_value());

    // AST and Inspector setup for editing tests
    // AST 與檢查器編輯測試配置
    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "SubmitBtn");
    const std::string btnUuid = btn->GetUuid();

    assert(root->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    sm.SetSelection(btnUuid);

    // Verify changing a color property via inspector.ChangeProperty
    // 驗證透過 Inspector 修改背景色屬性
    const core::Color expectedColor{ 0x33, 0x66, 0x99, 255 };
    [[maybe_unused]] const bool colorChangeOk = inspectorPanel.ChangeProperty("Background", designer::PropertyValue(expectedColor));
    assert(colorChangeOk);

    designer::WidgetNode* const btnNode = doc.FindByUuid(btnUuid);
    assert(btnNode != nullptr);
    [[maybe_unused]] const auto bgProp = btnNode->GetProperty("Background");
    assert(bgProp.has_value());
    assert(bgProp->Get<core::Color>().value() == expectedColor);

    // b) Verify Event Binding & Unbinding
    // b) 驗證事件綁定與解除綁定
    inspectorPanel.SetCurrentTab(inspector::InspectorTab::Events);
    [[maybe_unused]] const std::string autoHandler = inspectorPanel.AutoBindEvent("Click");
    assert(autoHandler == "OnSubmitBtnClick");

    const auto& eventBindings = btnNode->GetEventBindings();
    assert(eventBindings.size() == 1);
    assert(eventBindings[0].eventName == "Click");
    assert(eventBindings[0].handlerName == "OnSubmitBtnClick");

    [[maybe_unused]] const bool unbindOk = inspectorPanel.UnbindEvent("Click");
    assert(unbindOk);
    assert(btnNode->GetEventBindings().empty());

    // c) Verify Boolean Property Click Handling
    // c) 驗證布林屬性點擊切換處理
    inspectorPanel.SetCurrentTab(inspector::InspectorTab::Properties);
    [[maybe_unused]] const bool setFalseOk = inspectorPanel.ChangeProperty("IsEnabled", designer::PropertyValue(false));
    assert(setFalseOk);
    const auto boolProp = btnNode->GetProperty("IsEnabled");
    assert(boolProp.has_value());
    assert(boolProp->Get<bool>().value() == false);

    const bool currVal = boolProp->Get<bool>().value();
    [[maybe_unused]] const bool toggleOk = inspectorPanel.ChangeProperty("IsEnabled", designer::PropertyValue(!currVal));
    assert(toggleOk);
    [[maybe_unused]] const auto toggledProp = btnNode->GetProperty("IsEnabled");
    assert(toggledProp.has_value());
    assert(toggledProp->Get<bool>().value() == true);

    compat::println("  [PASS] Phase 8 defect fixes regression verified.");
}

/// <summary>
/// 10. Verifies typography & FontWeight enum options, parsing, and AST binding.
/// 10. 驗證字型與 FontWeight 列舉選項、解析及 AST 綁定。
/// </summary>
static auto TestTypographyAndFontWeightSupport() -> void {
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 10] Typography & FontWeight Enum Options, Parsing, and AST Binding...");

    // 1. Verify FontWeight and FontFamily enum options
    // 1. 驗證 FontWeight 與 FontFamily enum 選項
    const auto fwOptions = inspector::InheritanceMetadataRegistry::GetEnumOptions("FontWeight");
    assert(!fwOptions.empty());
    bool hasBold = false;
    bool hasNormal = false;
    for (const auto& opt : fwOptions) {
        if (opt == "Bold") hasBold = true;
        if (opt == "Normal") hasNormal = true;
    }
    assert(hasBold);
    assert(hasNormal);

    const auto ffOptions = inspector::InheritanceMetadataRegistry::GetEnumOptions("FontFamily");
    assert(!ffOptions.empty());
    bool hasSegoe = false;
    for (const auto& opt : ffOptions) {
        if (opt == "Segoe UI") hasSegoe = true;
    }
    assert(hasSegoe);

    // 2. Verify PropertyEditorModel::ParseEnum integer mapping for FontWeight
    // 2. 驗證 PropertyEditorModel::ParseEnum 針對 FontWeight 的整數對映
    [[maybe_unused]] const auto parsedBold = inspector::PropertyEditorModel::ParseEnum("FontWeight", "Bold");
    assert(parsedBold.has_value());
    assert(parsedBold->Is<std::int32_t>());
    assert(parsedBold->Get<std::int32_t>().value() == 700);

    [[maybe_unused]] const auto parsedNormal = inspector::PropertyEditorModel::ParseEnum("FontWeight", "Normal");
    assert(parsedNormal.has_value());
    assert(parsedNormal->Is<std::int32_t>());
    assert(parsedNormal->Get<std::int32_t>().value() == 400);

    [[maybe_unused]] const auto parsedSemiBold = inspector::PropertyEditorModel::ParseEnum("FontWeight", "SemiBold");
    assert(parsedSemiBold.has_value());
    assert(parsedSemiBold->Get<std::int32_t>().value() == 600);

    // 3. Verify PropertyEditorModel::ParseEnum enum mapping for Visibility
    // 3. 驗證 PropertyEditorModel::ParseEnum 針對 Visibility 的列舉對映
    [[maybe_unused]] const auto parsedVis = inspector::PropertyEditorModel::ParseEnum("Visibility", "Collapsed");
    assert(parsedVis.has_value());
    assert(parsedVis->Is<layout::Visibility>());
    assert(parsedVis->Get<layout::Visibility>().value() == layout::Visibility::Collapsed);

    // 4. Verify applying typography properties to AST via InspectorPanel
    // 4. 驗證 InspectorPanel 屬性套用至 AST
    designer::FormDocumentNode doc;
    designer::CommandHistoryManager history;
    surface::SelectionModel selection;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &selection);

    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto textBlock = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBlock, "labelTitle");
    textBlock->SetProperty("Text", designer::PropertyValue(std::string("Hello World")));
    const std::string tbUuid = textBlock->GetUuid();

    designer::WidgetNode* const rawTb = textBlock.get();
    static_cast<void>(root->AddChild(std::move(textBlock)));
    doc.SetRoot(std::move(root));

    selection.SetSelection(tbUuid);

    // Mutate FontWeight via inspector
    // 透過 inspector 修改 FontWeight
    [[maybe_unused]] const bool setFwOk = inspectorPanel.ChangeProperty("FontWeight", designer::PropertyValue(std::int32_t(700)));
    assert(setFwOk);
    [[maybe_unused]] const auto fwProp = rawTb->GetProperty("FontWeight");
    assert(fwProp.has_value());
    assert(fwProp->Get<std::int32_t>().value() == 700);

    // Mutate FontSize via inspector
    // 透過 inspector 修改 FontSize
    [[maybe_unused]] const bool setFsOk = inspectorPanel.ChangeProperty("FontSize", designer::PropertyValue(18.0));
    assert(setFsOk);
    [[maybe_unused]] const auto fsProp = rawTb->GetProperty("FontSize");
    assert(fsProp.has_value());
    assert(fsProp->Get<double>().value() == 18.0);

    // Mutate FontFamily via inspector
    // 透過 inspector 修改 FontFamily
    [[maybe_unused]] const bool setFfOk = inspectorPanel.ChangeProperty("FontFamily", designer::PropertyValue(std::string("Consolas")));
    assert(setFfOk);
    [[maybe_unused]] const auto ffProp = rawTb->GetProperty("FontFamily");
    assert(ffProp.has_value());
    assert(ffProp->Get<std::string>().value() == "Consolas");

    compat::println("  [PASS] Typography and FontWeight options & AST binding verified.");
}

/// <summary>
/// 11. Verifies Button background polymorphism, LiveFormRunner hex color parsing, and Inspector TextBox filtering.
/// 11. 驗證 Button 背景色多型、LiveFormRunner 色彩還原與 Inspector 內嵌 TextBox 過濾整合。
/// </summary>
static auto TestLiveRunButtonAndInspectorTextBoxIntegration() -> void {
    namespace core = cppui::core;
    namespace controls = cppui::controls;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 11] Button Background Polymorphism, LiveFormRunner & Real TextBox Inspector Integration...");

    // 1. Button background polymorphic assignment
    // 1. Button 背景色多型指派測試
    const std::shared_ptr<controls::Control> ctrl = std::make_shared<controls::Button>("ClickMe");
    const core::Color expectedBtnBg{ 220, 80, 60, 255 };
    ctrl->SetBackground(expectedBtnBg);
    assert(ctrl->GetBackground() == expectedBtnBg);

    // 2. LiveFormRunner Button instantiation with hex color parsing
    // 2. LiveFormRunner 實例化 Button 背景色還原測試 (包含 Hex 解析)
    designer::WidgetNode btnNode(designer::NodeType::Button, "OkButton");
    btnNode.SetProperty("Background", std::string("#336699"));
    btnNode.SetProperty("Content", std::string("確定"));
    const auto liveElem = preview::LiveFormRunner::CreateWidget(btnNode);
    assert(liveElem != nullptr);
    [[maybe_unused]] const auto liveBtn = std::dynamic_pointer_cast<controls::Button>(liveElem);
    assert(liveBtn != nullptr);
    assert(liveBtn->GetBackground() == (core::Color{ 0x33, 0x66, 0x99, 255 }));

    // 3. LiveFormRunner Border instantiation with hex color parsing
    // 3. LiveFormRunner 實例化 Border 背景色還原測試
    designer::WidgetNode borderNode(designer::NodeType::Border, "MainBorder");
    borderNode.SetProperty("Background", std::string("#123456"));
    borderNode.SetProperty("BorderBrush", std::string("#654321"));
    const auto liveBorderElem = preview::LiveFormRunner::CreateWidget(borderNode);
    assert(liveBorderElem != nullptr);
    [[maybe_unused]] const auto liveBorder = std::dynamic_pointer_cast<layout::Border>(liveBorderElem);
    assert(liveBorder != nullptr);
    assert(liveBorder->GetBackground() == (core::Color{ 0x12, 0x34, 0x56, 255 }));
    assert(liveBorder->GetBorderBrush() == (core::Color{ 0x65, 0x43, 0x21, 255 }));

    // 4. InspectorPanel embedded real TextBox visual tree and search filter
    // 4. InspectorPanel 嵌入之真實 TextBox 視覺樹與搜尋過濾驗證
    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "CanvasRoot");
    auto childBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "TargetButton");
    const std::string childUuid = childBtn->GetUuid();
    static_cast<void>(root->AddChild(std::move(childBtn)));
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel selection;
    selection.SetSelection(childUuid);

    inspector::InspectorPanel inspectorPanel(&doc, &history, &selection);
    // Verify InspectorPanel contains embedded TextBox child controls (search box & inline editor)
    // 驗證 InspectorPanel 已包含真實 TextBox 子元件 (搜尋框與行內編輯器)
    assert(inspectorPanel.GetVisualChildrenCount() >= 2);

    // Verify layout measure and arrange calls
    // 驗證排版測量與排列呼叫
    inspectorPanel.Measure(core::Size(320.0f, 600.0f));
    inspectorPanel.Arrange(core::Rect(0.0f, 0.0f, 320.0f, 600.0f));

    // Verify search filter
    // 驗證搜尋過濾
    inspectorPanel.SetFilterText("Width");
    assert(inspectorPanel.GetFilterText() == "Width");
    const auto filteredProps = inspectorPanel.GetInspectedProperties();
    assert(!filteredProps.empty());
    for (const auto& p : filteredProps) {
        // Property name must contain "width" (case-insensitive)
        // 屬性名稱應包含 "width" (不區分大小寫)
        std::string pName = p.name;
        for (char& ch : pName) {
            ch = static_cast<char>(std::tolower(static_cast<std::uint8_t>(ch)));
        }
        assert(pName.find("width") != std::string::npos);
    }

    // Reset search filter
    // 重設搜尋過濾
    inspectorPanel.SetFilterText("");
    assert(inspectorPanel.GetFilterText().empty());
    [[maybe_unused]] const auto allProps = inspectorPanel.GetInspectedProperties();
    assert(allProps.size() > filteredProps.size());

    // Verify direct property mutation and AST synchronization
    // 驗證屬性直接設定與 AST 連結
    [[maybe_unused]] const bool setWidthOk = inspectorPanel.ChangeProperty("Width", designer::PropertyValue(180.0));
    assert(setWidthOk);
    designer::WidgetNode* const targetNode = doc.FindByUuid(childUuid);
    assert(targetNode != nullptr);
    [[maybe_unused]] const auto widthProp = targetNode->GetProperty("Width");
    assert(widthProp.has_value());
    assert(widthProp->Get<double>().value() == 180.0);

    compat::println("  [PASS] Button background polymorphism, LiveFormRunner & Inspector TextBox integration verified.");
}

/// <summary>
/// 12. Verifies AutoSize and AutoSizeMode metadata registration, enum options, and FormDocument/WidgetNode inspection.
/// 12. 驗證 AutoSize 與 AutoSizeMode 屬性註冊、列舉選項與 FormDocument / WidgetNode 檢查器讀寫。
/// </summary>
static auto TestAutoSizeInspectorAndMetadata() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 12] AutoSize & AutoSizeMode Registry & Inspector Metadata Integration...");

    // 1. Verify Control (Button) contains AutoSize property
    // 1. 驗證 Control (Button) 包含 AutoSize 屬性
    const auto& btnProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::Button);
    bool btnHasAutoSize = false;
    for (const auto& p : btnProps) {
        if (p.name == "AutoSize") {
            btnHasAutoSize = true;
            assert(p.category == designer::PropertyCategory::Layout);
            assert(p.defaultValue.Is<bool>());
            assert(p.defaultValue.Get<bool>().value_or(true) == false);
        }
    }
    assert(btnHasAutoSize);

    // 2. Verify FormDocument contains AutoSize and AutoSizeMode properties
    // 2. 驗證 FormDocument 包含 AutoSize 與 AutoSizeMode 屬性
    const auto& formProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::FormDocument);
    bool formHasAutoSize = false;
    bool formHasAutoSizeMode = false;
    for (const auto& p : formProps) {
        if (p.name == "AutoSize") {
            formHasAutoSize = true;
            assert(p.category == designer::PropertyCategory::Layout);
            assert(p.defaultValue.Is<bool>());
            assert(p.defaultValue.Get<bool>().value_or(true) == false);
        }
        if (p.name == "AutoSizeMode") {
            formHasAutoSizeMode = true;
            assert(p.category == designer::PropertyCategory::Layout);
            assert(p.defaultValue.Is<std::string>());
            assert(p.defaultValue.Get<std::string>().value_or("") == "GrowAndShrink");
        }
    }
    assert(formHasAutoSize);
    assert(formHasAutoSizeMode);

    // 3. Verify AutoSizeMode enum options
    // 3. 驗證 AutoSizeMode 列舉選項
    [[maybe_unused]] const auto autoSizeModeOptions = inspector::InheritanceMetadataRegistry::GetEnumOptions("AutoSizeMode");
    assert(autoSizeModeOptions.size() == 2);
    assert(autoSizeModeOptions[0] == "GrowAndShrink");
    assert(autoSizeModeOptions[1] == "GrowOnly");

    // 4. Verify InspectorPanel reading and modifying AutoSize / AutoSizeMode when no node is selected (FormDocument)
    // 4. 驗證 InspectorPanel 在無選取 (FormDocument) 模式下讀取與修改 AutoSize / AutoSizeMode
    designer::FormDocumentNode doc;
    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel inspectorPanel(&doc, &history, &sm);

    // Read FormDocument default values
    // 讀取 FormDocument 預設值
    [[maybe_unused]] const auto formInspectedProps = inspectorPanel.GetInspectedProperties();
    [[maybe_unused]] const auto formAutoSizeProp = inspectorPanel.FindProperty("AutoSize");
    assert(formAutoSizeProp.has_value());
    assert(formAutoSizeProp->currentValue.Is<bool>());
    assert(formAutoSizeProp->currentValue.Get<bool>().value_or(true) == false);

    [[maybe_unused]] const auto formAutoSizeModeProp = inspectorPanel.FindProperty("AutoSizeMode");
    assert(formAutoSizeModeProp.has_value());
    assert(formAutoSizeModeProp->currentValue.Is<std::string>());
    assert(formAutoSizeModeProp->currentValue.Get<std::string>().value_or("") == "GrowAndShrink");
    assert(formAutoSizeModeProp->enumOptions.size() == 2);

    // Change FormDocument AutoSize to true
    // 修改 FormDocument AutoSize 為 true
    [[maybe_unused]] const bool changeAutoSizeOk = inspectorPanel.ChangeProperty("AutoSize", designer::PropertyValue(true));
    assert(changeAutoSizeOk);
    assert(doc.GetSettings().autoSize == true);

    // Change FormDocument AutoSizeMode to "GrowOnly"
    // 修改 FormDocument AutoSizeMode 為 "GrowOnly"
    [[maybe_unused]] const bool changeModeOk = inspectorPanel.ChangeProperty("AutoSizeMode", designer::PropertyValue(std::string("GrowOnly")));
    assert(changeModeOk);
    assert(doc.GetSettings().autoSizeMode == "GrowOnly");

    // Re-read updated values via Inspector
    // 重新透過 Inspector 讀取更新後的數值
    [[maybe_unused]] const auto updatedAutoSizeProp = inspectorPanel.FindProperty("AutoSize");
    assert(updatedAutoSizeProp.has_value());
    assert(updatedAutoSizeProp->currentValue.Get<bool>().value_or(false) == true);

    [[maybe_unused]] const auto updatedModeProp = inspectorPanel.FindProperty("AutoSizeMode");
    assert(updatedModeProp.has_value());
    assert(updatedModeProp->currentValue.Get<std::string>().value_or("") == "GrowOnly");

    // 5. Verify modifying AutoSize on a control node
    // 5. 驗證控制項節點之 AutoSize 修改
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "CanvasRoot");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "MyButton");
    const std::string btnUuid = btn->GetUuid();
    static_cast<void>(root->AddChild(std::move(btn)));
    doc.SetRoot(std::move(root));

    sm.SetSelection(btnUuid);
    [[maybe_unused]] const bool setBtnAutoSizeOk = inspectorPanel.ChangeProperty("AutoSize", designer::PropertyValue(true));
    assert(setBtnAutoSizeOk);

    designer::WidgetNode* const node = doc.FindByUuid(btnUuid);
    assert(node != nullptr);
    [[maybe_unused]] const auto nodeAutoSize = node->GetProperty("AutoSize");
    assert(nodeAutoSize.has_value());
    assert(nodeAutoSize->Is<bool>());
    assert(nodeAutoSize->Get<bool>().value_or(false) == true);

    compat::println("  [PASS] AutoSize & AutoSizeMode registry & inspector metadata integration verified.");
}

/// <summary>
/// 13. Verifies custom Name and MemberName editing, identifier validation, and Undo/Redo.
/// 13. 驗證各元件自定義名稱 (Name) 與成員識別碼 (MemberName) 編輯、驗證及 Undo/Redo 復原。
/// </summary>
static auto TestCustomWidgetNameAndMemberName() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Test 13] Custom Widget Name & MemberName Editing with Undo/Redo...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "mainCanvas");
    auto btn1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button1");
    auto btn2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button2");
    const std::string btn1Uuid = btn1->GetUuid();
    static_cast<void>(root->AddChild(std::move(btn1)));
    static_cast<void>(root->AddChild(std::move(btn2)));
    doc.SetRoot(std::move(root));

    designer::CommandHistoryManager history;
    surface::SelectionModel sm;
    inspector::InspectorPanel panel(&doc, &history, &sm);
    sm.SetSelection(btn1Uuid);

    const auto nameProp = panel.FindProperty("Name");
    const auto memberProp = panel.FindProperty("MemberName");
    assert(nameProp.has_value());
    assert(memberProp.has_value());
    assert(nameProp->currentValue.Get<std::string>().value_or("") == "button1");
    assert(memberProp->currentValue.Get<std::string>().value_or("") == "button1");

    // 1. Valid C++ identifier updates both Name and MemberName
    // 1. 合法識別碼會同步更新 Name 與 MemberName
    assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("btnSubmit"))));
    assert(doc.FindByUuid(btn1Uuid)->GetName() == "btnSubmit");
    assert(panel.FindProperty("MemberName")->currentValue.Get<std::string>().value_or("") == "btnSubmit");

    // 2. Arbitrary display label preserves valid MemberName while updating DisplayName
    // 2. 任意自訂顯示標籤保留合法 C++ 識別碼並更新 DisplayName
    assert(panel.ChangeProperty("Name", designer::PropertyValue(std::string("送出表單按鈕"))));
    assert(doc.FindByUuid(btn1Uuid)->GetName() == "btnSubmit");
    assert(panel.FindProperty("Name")->currentValue.Get<std::string>().value_or("") == "送出表單按鈕");

    // 3. Duplicate or invalid MemberName is rejected
    // 3. 重複或非法之 MemberName 應被拒絕
    assert(!panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("button2"))));
    assert(!panel.ChangeProperty("MemberName", designer::PropertyValue(std::string("123invalid"))));

    // 4. Undo restores previous Name & MemberName
    // 4. Undo 正確還原名稱
    assert(history.Undo(doc).has_value());
    assert(panel.FindProperty("Name")->currentValue.Get<std::string>().value_or("") == "btnSubmit");
    assert(history.Undo(doc).has_value());
    assert(doc.FindByUuid(btn1Uuid)->GetName() == "button1");

    compat::println("  [PASS] Custom Name & MemberName editing and Undo/Redo verified.");
}

/// <summary>
/// 14. Verifies SerialPort and BluetoothPort inspector metadata, events, and enum options.
/// 14. 驗證 SerialPort 與 BluetoothPort 屬性、事件與列舉選項之 Metadata 註冊。
/// </summary>
static auto TestSerialAndBluetoothMetadata() -> void {
    namespace designer = cppui::designer;
    namespace inspector = cppui::designer::inspector;
    compat::println("[Test 14] SerialPort & BluetoothPort Inspector Metadata...");

    const auto& serialProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::SerialPort);
    const auto& serialEvents = inspector::InheritanceMetadataRegistry::GetEventDescriptorsForType(designer::NodeType::SerialPort);
    assert(serialProps.size() >= 10U);
    assert(serialEvents.size() == 3U);

    bool foundNewLine = false;
    for (const auto& p : serialProps) {
        if (p.name == "NewLine") {
            foundNewLine = true;
            assert(p.defaultValue.Get<std::string>().value_or("") == "\n");
        }
    }
    assert(foundNewLine);

    const auto& btProps = inspector::InheritanceMetadataRegistry::GetDescriptorsForType(designer::NodeType::BluetoothPort);
    const auto& btEvents = inspector::InheritanceMetadataRegistry::GetEventDescriptorsForType(designer::NodeType::BluetoothPort);
    assert(btProps.size() >= 6U);
    assert(btEvents.size() == 3U);

    assert(!inspector::InheritanceMetadataRegistry::GetEnumOptions("BaudRate").empty());
    assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("DataBits").size() == 4U);
    assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("Parity").size() == 5U);
    assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("StopBits").size() == 3U);
    assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("FlowControl").size() == 3U);
    assert(inspector::InheritanceMetadataRegistry::GetEnumOptions("Role").size() == 2U);

    compat::println("  [PASS] SerialPort & BluetoothPort metadata verified.");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=== CPPUI Designer Phase 4 Inspector Test Suite ===");

    TestInheritanceMetadataRegistry();
    TestMultiSelectionIntersectionAndMixed();
    TestContextAwareAttachedProperties();
    TestPropertyEditorsAndThemeTokens();
    TestInputDefenseAndBoundarySafety();
    TestEventAutoNamingAndAstBinding();
    TestBatchMacroCommandUndoRedo();
    TestResetToDefaultIntegrity();
    TestDefectFixesRegression();
    TestTypographyAndFontWeightSupport();
    TestLiveRunButtonAndInspectorTextBoxIntegration();
    TestAutoSizeInspectorAndMetadata();
    TestCustomWidgetNameAndMemberName();
    TestSerialAndBluetoothMetadata();

    compat::println("=== All Phase 4 Inspector Tests Passed Successfully! ===");
    return 0;
}
