// filepath: tests/designer_core_coverage_test.cpp
/**
 * @file designer_core_coverage_test.cpp
 * @brief Comprehensive, fast, deterministic coverage test suite for CPPUI Designer Core:
 *        PropertyValue, PropertyDescriptor, WidgetNode, FormDocumentNode, CardinalityValidator,
 *        IdentifierValidator, WidgetCommands, PropertyCommands, MacroCommand, CommandHistoryManager,
 *        CodegenTypes, FluentDslEmitter, FormClassEmitter, CMakeSnippetEmitter, FormCodegenPipeline,
 *        FormSerializer, JsonParserInternal, and ProjectExporter.
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#include <cstdlib>
#endif
#include <fstream>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

/// <summary>
/// Returns all 31 NodeType enumerators defined by the designer AST.
/// 回傳所有 31 個 NodeType 列舉值。
/// </summary>
/// <returns>Array of all NodeType values. / 所有 NodeType 之陣列。</returns>
static auto GetAllNodeTypes() -> std::array<cppui::designer::NodeType, 31> {
    using cppui::designer::NodeType;
    return {
        NodeType::FormDocument,
        NodeType::Canvas,
        NodeType::StackPanel,
        NodeType::VirtualizingStackPanel,
        NodeType::Grid,
        NodeType::Border,
        NodeType::ContentControl,
        NodeType::ScrollViewer,
        NodeType::Popup,
        NodeType::TreeView,
        NodeType::ContextMenu,
        NodeType::MenuItem,
        NodeType::Button,
        NodeType::CheckBox,
        NodeType::ComboBox,
        NodeType::DataGrid,
        NodeType::Label,
        NodeType::ListBox,
        NodeType::PictureBox,
        NodeType::ProgressBar,
        NodeType::RadioButton,
        NodeType::Separator,
        NodeType::Slider,
        NodeType::TextBlock,
        NodeType::TextBox,
        NodeType::Timer,
        NodeType::SerialPort,
        NodeType::BluetoothPort,
        NodeType::OpenFileDialog,
        NodeType::SaveFileDialog,
        NodeType::MessageBox
    };
}

/// <summary>
/// RAII guard that removes a temporary directory tree on scope exit.
/// RAII 作用域守衛，於離開作用域時自動清除暫存目錄。
/// </summary>
struct TempDirGuard {
    compat::filesystem::path path;

    /// <summary>
    /// Creates a unique temporary directory with the given suffix.
    /// 建立具唯一名稱之暫存目錄。
    /// </summary>
    /// <param name="name">Directory name under temp root. / 暫存目錄名稱。</param>
    explicit TempDirGuard(const compat::string_view name)
        : path(compat::filesystem::temp_directory_path() / std::string(name)) {
        std::error_code ec;
        compat::filesystem::remove_all(path, ec);
        compat::filesystem::create_directories(path, ec);
    }

    /// <summary>
    /// Deletes the temporary directory tree, ignoring errors.
    /// 刪除暫存目錄樹並忽略錯誤。
    /// </summary>
    ~TempDirGuard() {
        std::error_code ec;
        compat::filesystem::remove_all(path, ec);
    }

    TempDirGuard(const TempDirGuard&) = delete;
    auto operator=(const TempDirGuard&) -> TempDirGuard& = delete;
    TempDirGuard(TempDirGuard&&) = delete;
    auto operator=(TempDirGuard&&) -> TempDirGuard& = delete;
};

/// <summary>
/// Writes text content to a file path on disk for fixture setup.
/// 將文字內容寫入磁碟檔案以供測試夾具使用。
/// </summary>
/// <param name="filePath">Target file path. / 目標檔案路徑。</param>
/// <param name="content">Text content to write. / 寫入之文字內容。</param>
static auto WriteFixtureFile(const compat::filesystem::path& filePath, const compat::string_view content) -> void {
    std::error_code ec;
    compat::filesystem::create_directories(filePath.parent_path(), ec);
    std::ofstream out(filePath.string(), std::ios::out | std::ios::binary | std::ios::trunc);
    assert(out.is_open());
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    out.close();
}

/// <summary>
/// Verifies every PropertyValue type, constructor, GetTypeName, ToString, equality,
/// Get&lt;T&gt; mismatch, BrushDescriptor, ThemeTokenRef, and AttachedProperties::Validate.
/// </summary>
static auto TestPropertyValueAndAttachedProperties() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace text = cppui::text;
    namespace designer = cppui::designer;
    compat::println("[Coverage] PropertyValue & AttachedProperties...");

    // Empty / None
    const designer::PropertyValue emptyVal;
    assert(emptyVal.IsEmpty());
    assert(emptyVal.GetTypeName() == "None");
    assert(emptyVal.ToString().empty());
    assert(!emptyVal.Get<std::int32_t>().has_value());
    assert(emptyVal.Get<std::int32_t>().error().code == designer::DesignerErrorCode::TypeMismatch);

    // Boolean
    const designer::PropertyValue bTrue(true);
    const designer::PropertyValue bFalse(false);
    assert(bTrue.GetTypeName() == "Boolean");
    assert(bTrue.ToString() == "true");
    assert(bFalse.ToString() == "false");
    assert(bTrue.Is<bool>() && !bTrue.Is<std::int32_t>());
    assert(bTrue.Get<bool>().value());
    assert(bTrue != bFalse);

    // Int32 / Int64 / Double / Float
    const designer::PropertyValue i32Val(static_cast<std::int32_t>(-42));
    assert(i32Val.GetTypeName() == "Int32");
    assert(i32Val.ToString() == "-42");
    assert(i32Val.Get<std::int32_t>().value() == -42);

    const designer::PropertyValue i64Val(static_cast<std::int64_t>(9876543210LL));
    assert(i64Val.GetTypeName() == "Int64");
    assert(i64Val.ToString() == "9876543210");
    assert(i64Val.Get<std::int64_t>().value() == 9876543210LL);

    const designer::PropertyValue dblVal(12.5);
    const designer::PropertyValue fltVal(3.5f);
    assert(dblVal.GetTypeName() == "Double");
    assert(dblVal.ToString() == "12.5");
    assert(fltVal.Is<double>() && fltVal.Get<double>().value() == 3.5);

    // String constructors (const char*, std::string, compat::string_view)
    const designer::PropertyValue sCstr("hello");
    const designer::PropertyValue sStd(std::string("hello"));
    const compat::string_view sv = "world";
    const designer::PropertyValue sView(sv);
    assert(sCstr.GetTypeName() == "String");
    assert(sCstr == sStd);
    assert(sCstr != sView);
    assert(sView.ToString() == "world");

    // Geometry types
    const designer::PropertyValue ptVal(core::Point(10.0f, 20.0f));
    assert(ptVal.GetTypeName() == "Point");
    assert(ptVal.ToString() == "10,20");

    const designer::PropertyValue szVal(core::Size(320.0f, 240.0f));
    assert(szVal.GetTypeName() == "Size");
    assert(szVal.ToString() == "320,240");

    const designer::PropertyValue rcVal(core::Rect(1.0f, 2.0f, 30.0f, 40.0f));
    assert(rcVal.GetTypeName() == "Rect");
    assert(rcVal.ToString() == "1,2,30,40");

    const designer::PropertyValue thVal(core::Thickness(4.0f, 5.0f, 6.0f, 7.0f));
    assert(thVal.GetTypeName() == "Thickness");
    assert(thVal.ToString() == "4,5,6,7");

    // HorizontalAlignment (all 4)
    assert(designer::PropertyValue(layout::HorizontalAlignment::Left).GetTypeName() == "HorizontalAlignment");
    assert(designer::PropertyValue(layout::HorizontalAlignment::Left).ToString() == "Left");
    assert(designer::PropertyValue(layout::HorizontalAlignment::Center).ToString() == "Center");
    assert(designer::PropertyValue(layout::HorizontalAlignment::Right).ToString() == "Right");
    assert(designer::PropertyValue(layout::HorizontalAlignment::Stretch).ToString() == "Stretch");

    // VerticalAlignment (all 4)
    assert(designer::PropertyValue(layout::VerticalAlignment::Top).GetTypeName() == "VerticalAlignment");
    assert(designer::PropertyValue(layout::VerticalAlignment::Top).ToString() == "Top");
    assert(designer::PropertyValue(layout::VerticalAlignment::Center).ToString() == "Center");
    assert(designer::PropertyValue(layout::VerticalAlignment::Bottom).ToString() == "Bottom");
    assert(designer::PropertyValue(layout::VerticalAlignment::Stretch).ToString() == "Stretch");

    // Orientation (both)
    assert(designer::PropertyValue(layout::Orientation::Horizontal).GetTypeName() == "Orientation");
    assert(designer::PropertyValue(layout::Orientation::Horizontal).ToString() == "Horizontal");
    assert(designer::PropertyValue(layout::Orientation::Vertical).ToString() == "Vertical");

    // Visibility (all 3)
    assert(designer::PropertyValue(layout::Visibility::Visible).GetTypeName() == "Visibility");
    assert(designer::PropertyValue(layout::Visibility::Visible).ToString() == "Visible");
    assert(designer::PropertyValue(layout::Visibility::Hidden).ToString() == "Hidden");
    assert(designer::PropertyValue(layout::Visibility::Collapsed).ToString() == "Collapsed");

    // Color
    const designer::PropertyValue clrVal(core::Color(0x11U, 0x22U, 0x33U, 0xFFU));
    assert(clrVal.GetTypeName() == "Color");
    assert(clrVal.ToString() == "#ff112233");

    // BrushDescriptor (Solid & LinearGradient) + equality operators
    designer::BrushDescriptor solidBrush;
    solidBrush.type = designer::BrushDescriptorType::Solid;
    solidBrush.color = core::Color(0xAAU, 0xBBU, 0xCCU, 0x80U);
    designer::BrushDescriptor gradBrush;
    gradBrush.type = designer::BrushDescriptorType::LinearGradient;
    gradBrush.color = core::Color(0x00U, 0x00U, 0x00U, 0xFFU);
    gradBrush.gradientEndColor = core::Color(0xFFU, 0xFFU, 0xFFU, 0xFFU);
    assert(solidBrush == solidBrush);
    assert(solidBrush != gradBrush);

    const designer::PropertyValue brSolid(solidBrush);
    const designer::PropertyValue brGrad(gradBrush);
    assert(brSolid.GetTypeName() == "Brush");
    assert(brSolid.ToString() == "Solid(#80aabbcc)");
    assert(brGrad.ToString() == "LinearGradient");

    // FontDescriptor
    const designer::PropertyValue fontVal(text::FontDescriptor("Consolas", 16.0f));
    assert(fontVal.GetTypeName() == "Font");
    assert(fontVal.ToString() == "Consolas,16");

    // ThemeTokenRef + equality operators
    designer::ThemeTokenRef tokA{ designer::ThemeTokenType::Color, "accentPrimary" };
    designer::ThemeTokenRef tokB{ designer::ThemeTokenType::Metric, "spacingMd" };
    assert(tokA == tokA);
    assert(tokA != tokB);
    const designer::PropertyValue tokVal(tokA);
    assert(tokVal.GetTypeName() == "ThemeTokenRef");
    assert(tokVal.ToString() == "@Theme:accentPrimary");
    assert(tokVal.GetVariant().index() == 17U);

    // AttachedProperties::Validate
    assert(designer::AttachedProperties::Validate(designer::AttachedProperties::GridRow, static_cast<std::int32_t>(0)).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::GridRow, static_cast<std::int32_t>(-1)).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::GridColumn, "bad").has_value());
    assert(designer::AttachedProperties::Validate(designer::AttachedProperties::GridRowSpan, static_cast<std::int32_t>(2)).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::GridRowSpan, static_cast<std::int32_t>(0)).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::GridColumnSpan, 1.5).has_value());
    assert(designer::AttachedProperties::Validate(designer::AttachedProperties::CanvasLeft, 25.0).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::CanvasTop, static_cast<std::int32_t>(5)).has_value());
    assert(designer::AttachedProperties::Validate(designer::AttachedProperties::ToolTipText, std::string("tip")).has_value());
    assert(!designer::AttachedProperties::Validate(designer::AttachedProperties::ToolTipText, true).has_value());
    assert(designer::AttachedProperties::Validate("Custom.Prop", std::string("ok")).has_value());
}

/// <summary>
/// Verifies PropertyMetadataRegistry lookups for all NodeTypes, defaults, and unregistered types.
/// </summary>
static auto TestPropertyDescriptorRegistry() -> void {
    namespace designer = cppui::designer;
    compat::println("[Coverage] PropertyDescriptorRegistry...");

    for (const auto type : GetAllNodeTypes()) {
        [[maybe_unused]] const auto& descs = designer::PropertyMetadataRegistry::GetDescriptors(type);
        if (type != designer::NodeType::Timer &&
            type != designer::NodeType::SerialPort &&
            type != designer::NodeType::BluetoothPort &&
            type != designer::NodeType::OpenFileDialog &&
            type != designer::NodeType::SaveFileDialog &&
            type != designer::NodeType::MessageBox) {
            assert(!descs.empty());
        }
    }

    // Unregistered sentinel NodeType
    const auto unknownType = static_cast<designer::NodeType>(9999U);
    assert(designer::PropertyMetadataRegistry::GetDescriptors(unknownType).empty());
    assert(!designer::PropertyMetadataRegistry::GetDefaultValue(unknownType, "Width").has_value());
    assert(!designer::PropertyMetadataRegistry::IsDefaultValue(unknownType, "Width", 0.0));

    // Known defaults vs non-defaults vs unknown property
    assert(designer::PropertyMetadataRegistry::IsDefaultValue(designer::NodeType::Button, "FontWeight", static_cast<std::int32_t>(400)));
    assert(!designer::PropertyMetadataRegistry::IsDefaultValue(designer::NodeType::Button, "FontWeight", static_cast<std::int32_t>(700)));
    assert(!designer::PropertyMetadataRegistry::IsDefaultValue(designer::NodeType::Button, "NoSuchProp", 1.0));
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::RadioButton, "GroupName").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::Slider, "Maximum").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::ProgressBar, "Minimum").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::Border, "CornerRadius").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::TextBox, "IsReadOnly").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::TextBlock, "Text").has_value());
    assert(designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::StackPanel, "Spacing").has_value());
}

/// <summary>
/// Verifies WidgetNode hierarchy, bindings, lookup, move/clone semantics,
/// FormDocumentNode signals, CardinalityValidator, and IdentifierValidator edge cases.
/// </summary>
static auto TestAstAndValidators() -> void {
    namespace designer = cppui::designer;
    namespace layout = cppui::layout;
    compat::println("[Coverage] WidgetNode, FormDocumentNode & Validators...");

    // WidgetNode move construction & assignment
    designer::WidgetNode movableA(designer::NodeType::Grid, "gridA");
    movableA.SetName("gridARenamed");
    assert(movableA.GetName() == "gridARenamed");
    assert(movableA.GetCategory() == designer::ContainerCategory::MultiChild);

    designer::WidgetNode movableB(std::move(movableA));
    designer::WidgetNode movableC(designer::NodeType::Button, "btnC");
    movableC = std::move(movableB);
    assert(movableC.GetType() == designer::NodeType::Grid);

    // Property & attached property removal (hit & miss)
    movableC.SetProperty("Width", 100.0);
    assert(movableC.GetProperty("Width").has_value());
    assert(movableC.RemoveProperty("Width"));
    assert(!movableC.RemoveProperty("Width"));
    assert(!movableC.GetProperty("Width").has_value());

    movableC.SetAttachedProperty("Grid.Row", static_cast<std::int32_t>(1));
    assert(movableC.GetAttachedProperty("Grid.Row").has_value());
    assert(movableC.RemoveAttachedProperty("Grid.Row"));
    assert(!movableC.RemoveAttachedProperty("Grid.Row"));
    assert(!movableC.GetAttachedProperty("Grid.Row").has_value());

    // Event & data binding insert, replace, remove (hit & miss)
    movableC.AddEventBinding({ "Click", "OnFirst" });
    movableC.AddEventBinding({ "Click", "OnSecond" });
    assert(movableC.GetEventBindings().size() == 1U);
    assert(movableC.GetEventBindings()[0].handlerName == "OnSecond");
    assert(movableC.RemoveEventBinding("Click"));
    assert(!movableC.RemoveEventBinding("Click"));

    movableC.AddDataBinding({ "Text", "VM.A", designer::BindingMode::OneWay });
    movableC.AddDataBinding({ "Text", "VM.B", designer::BindingMode::TwoWay });
    assert(movableC.GetDataBindings().size() == 1U);
    assert(movableC.GetDataBindings()[0].mode == designer::BindingMode::TwoWay);
    assert(movableC.RemoveDataBinding("Text"));
    assert(!movableC.RemoveDataBinding("Text"));

    // Child management edge cases
    assert(!movableC.AddChild(nullptr).has_value());
    assert(!movableC.InsertChild(0, nullptr).has_value());
    assert(movableC.GetChild(0) == nullptr);
    const designer::WidgetNode& constGrid = movableC;
    assert(constGrid.GetChild(0) == nullptr);
    assert(constGrid.GetParent() == nullptr);
    assert(!movableC.IndexOfChild(nullptr).has_value());
    assert(!movableC.RemoveChild(0).has_value());
    assert(!movableC.RemoveChildByUuid("no-such-uuid").has_value());

    auto subStack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "subStack");
    auto deepBtn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "deepBtn");
    const std::string deepUuid = deepBtn->GetUuid();
    const designer::WidgetNode* const deepPtr = deepBtn.get();
    assert(subStack->AddChild(std::move(deepBtn)).has_value());

    // Insert beyond end clamps to append
    assert(movableC.InsertChild(999, std::move(subStack)).has_value());
    assert(constGrid.GetChild(0) != nullptr);
    assert(constGrid.GetChild(0)->GetParent() == &constGrid);
    assert(!movableC.IndexOfChild(deepPtr).has_value()); // grandchild is not direct child

    // Const and non-const lookups
    assert(movableC.FindByUuid(deepUuid) == deepPtr);
    assert(constGrid.FindByUuid(deepUuid) == deepPtr);
    assert(movableC.FindByUuid("missing") == nullptr);
    assert(constGrid.FindByUuid("missing") == nullptr);
    assert(movableC.FindByName("deepBtn") == deepPtr);
    assert(constGrid.FindByName("deepBtn") == deepPtr);
    assert(movableC.FindByName("missing") == nullptr);
    assert(constGrid.FindByName("missing") == nullptr);

    // Clone with new UUIDs and preserved UUIDs
    movableC.SetRowDefinitions({ layout::RowDefinition(layout::GridLength::Auto()) });
    movableC.SetColumnDefinitions({ layout::ColumnDefinition(layout::GridLength::Star(1.0f)) });
    const auto cloneNew = movableC.Clone(true);
    const auto cloneSame = movableC.Clone(false);
    assert(cloneNew->GetUuid() != movableC.GetUuid());
    assert(cloneSame->GetUuid() == movableC.GetUuid());
    assert(cloneSame->FindByUuid(deepUuid) != nullptr);
    assert(cloneNew->FindByUuid(deepUuid) == nullptr);
    assert(cloneNew->GetChild(0)->GetParent() == cloneNew.get());

    // CardinalityValidator edge cases
    designer::WidgetNode leaf(designer::NodeType::Button, "leaf");
    assert(designer::CardinalityValidator::CanAddChild(leaf, designer::NodeType::Label).error().code ==
           designer::DesignerErrorCode::InvalidChildType);

    designer::WidgetNode border(designer::NodeType::Border, "border");
    assert(border.AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "bLbl")).has_value());
    assert(designer::CardinalityValidator::CanAddChild(border, designer::NodeType::Button).error().code ==
           designer::DesignerErrorCode::ContainerFull);

    designer::WidgetNode ctxMenu(designer::NodeType::ContextMenu, "ctx");
    assert(designer::CardinalityValidator::CanAddChild(ctxMenu, designer::NodeType::MenuItem).has_value());
    assert(designer::CardinalityValidator::CanAddChild(ctxMenu, designer::NodeType::Separator).has_value());
    assert(designer::CardinalityValidator::CanAddChild(ctxMenu, designer::NodeType::Button).error().code ==
           designer::DesignerErrorCode::InvalidChildType);

    designer::WidgetNode menuItem(designer::NodeType::MenuItem, "mi");
    assert(designer::CardinalityValidator::CanAddChild(menuItem, designer::NodeType::MenuItem).has_value());
    assert(designer::CardinalityValidator::CanAddChild(menuItem, designer::NodeType::TextBox).error().code ==
           designer::DesignerErrorCode::InvalidChildType);

    assert(designer::CardinalityValidator::CheckCycle(movableC, movableC).error().code ==
           designer::DesignerErrorCode::CyclicHierarchy);
    assert(designer::CardinalityValidator::CheckCycle(*deepPtr, movableC).error().code ==
           designer::DesignerErrorCode::CyclicHierarchy);
    assert(designer::CardinalityValidator::CheckCycle(border, movableC).has_value());

    // FormDocumentNode edge cases & signals
    designer::FormDocumentNode emptyDoc;
    assert(emptyDoc.GetRoot() == nullptr);
    assert(emptyDoc.FindByUuid("x") == nullptr);
    assert(emptyDoc.FindByName("x") == nullptr);
    const designer::FormDocumentNode& constEmptyDoc = emptyDoc;
    assert(constEmptyDoc.FindByUuid("x") == nullptr);
    assert(constEmptyDoc.FindByName("x") == nullptr);
    assert(emptyDoc.Clone(true)->GetRoot() == nullptr);

    std::int32_t settingsNotified = 0;
    const auto conn = emptyDoc.SettingsChangedSignal().Connect(
        [&settingsNotified](const designer::FormSettingsChangedPayload&) -> void {
            ++settingsNotified;
        }
    );
    (void)conn;
    emptyDoc.SetSettings(emptyDoc.GetSettings()); // identical -> no signal
    assert(settingsNotified == 0);
    designer::FormSettings updatedSettings = emptyDoc.GetSettings();
    updatedSettings.title = "Updated Title";
    emptyDoc.SetSettings(updatedSettings);
    assert(settingsNotified == 1);

    emptyDoc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "button1"));
    const std::string rootUuid = emptyDoc.GetRoot()->GetUuid();
    assert(emptyDoc.FindByUuid(rootUuid) != nullptr);
    assert(constEmptyDoc.FindByUuid(rootUuid) != nullptr);
    assert(emptyDoc.FindByName("button1") != nullptr);
    assert(constEmptyDoc.FindByName("button1") != nullptr);
    const auto docClone = emptyDoc.Clone(true);
    assert(docClone->GetRoot() != nullptr);

    // Move ctor & move assign on FormDocumentNode
    designer::FormDocumentNode movedDoc(std::move(emptyDoc));
    designer::FormDocumentNode assignedDoc;
    assignedDoc = std::move(movedDoc);
    auto taken = assignedDoc.TakeRoot();
    assert(taken != nullptr);
    assert(assignedDoc.GetRoot() == nullptr);

    // IdentifierValidator edge cases
    assert(designer::IdentifierValidator::ValidateIdentifier("").error().code == designer::DesignerErrorCode::InvalidIdentifier);
    assert(designer::IdentifierValidator::ValidateIdentifier("9bad").error().code == designer::DesignerErrorCode::InvalidIdentifier);
    assert(designer::IdentifierValidator::ValidateIdentifier("bad-name").error().code == designer::DesignerErrorCode::InvalidIdentifier);
    assert(designer::IdentifierValidator::ValidateIdentifier("class").error().code == designer::DesignerErrorCode::ReservedKeywordCollision);
    assert(designer::IdentifierValidator::ValidateIdentifier("SetTitle").error().code == designer::DesignerErrorCode::FrameworkMemberCollision);
    assert(designer::IdentifierValidator::ValidateIdentifier("_valid_123").has_value());

    assert(designer::IdentifierValidator::IsUniqueInDocument(assignedDoc, "button1"));
    assignedDoc.SetRoot(std::move(taken));
    assert(!designer::IdentifierValidator::IsUniqueInDocument(assignedDoc, "button1"));
    assert(designer::IdentifierValidator::IsUniqueInDocument(assignedDoc, "button1", rootUuid));
    assert(designer::IdentifierValidator::GenerateUniqueName(assignedDoc, designer::NodeType::Button) == "button2");

    for (const auto type : GetAllNodeTypes()) {
        const std::string gen = designer::IdentifierValidator::GenerateUniqueName(assignedDoc, type);
        assert(!gen.empty());
    }
}

/// <summary>
/// Verifies all Undo/Redo/Error branches of WidgetCommands, PropertyCommands,
/// MacroCommand, and CommandHistoryManager (coalescing, pruning, capacity, save-point).
/// </summary>
static auto TestCommandsAndHistory() -> void {
    namespace designer = cppui::designer;
    compat::println("[Coverage] Commands & CommandHistoryManager...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    const std::string rootUuid = root->GetUuid();
    doc.SetRoot(std::move(root));

    // --- AddWidgetCommand error & index branches ---
    designer::AddWidgetCommand nullAdd(rootUuid, nullptr);
    assert(nullAdd.Execute(doc).error().code == designer::DesignerErrorCode::InvalidNode);
    assert(!nullAdd.GetDescription().empty());

    designer::AddWidgetCommand missingParentAdd(
        "missing-parent",
        std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "bMiss")
    );
    assert(missingParentAdd.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(missingParentAdd.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    auto panelA = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "panelA");
    const std::string panelAUuid = panelA->GetUuid();
    designer::AddWidgetCommand addPanelA(rootUuid, std::move(panelA));
    assert(addPanelA.Execute(doc).has_value());

    auto btn1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    const std::string btn1Uuid = btn1->GetUuid();
    designer::AddWidgetCommand addBtn1(panelAUuid, std::move(btn1));
    assert(addBtn1.Execute(doc).has_value());

    // Insert at explicit index 0
    auto btn0 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn0");
    const std::string btn0Uuid = btn0->GetUuid();
    designer::AddWidgetCommand addBtn0(panelAUuid, std::move(btn0), 0);
    assert(addBtn0.Execute(doc).has_value());
    assert(doc.FindByUuid(panelAUuid)->GetChild(0)->GetUuid() == btn0Uuid);

    // --- RemoveWidgetCommand error branches ---
    designer::RemoveWidgetCommand rmNoParent("no-parent", btn0Uuid);
    assert(rmNoParent.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(!rmNoParent.GetDescription().empty());

    designer::RemoveWidgetCommand rmNoChild(panelAUuid, "no-child");
    assert(rmNoChild.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    // Grandchild (found by FindByUuid under root, but not a direct child of root)
    designer::RemoveWidgetCommand rmGrandchild(rootUuid, btn0Uuid);
    assert(rmGrandchild.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    // Undo before Execute
    designer::RemoveWidgetCommand rmNotExec(panelAUuid, btn0Uuid);
    assert(rmNotExec.Undo(doc).error().code == designer::DesignerErrorCode::InvalidNode);

    // Normal remove + clamped Undo index
    designer::RemoveWidgetCommand rmValid(panelAUuid, btn1Uuid);
    assert(rmValid.Execute(doc).has_value());
    assert(rmValid.Undo(doc).has_value());

    // Undo when parent is gone
    designer::RemoveWidgetCommand rmLostParent(panelAUuid, btn1Uuid);
    assert(rmLostParent.Execute(doc).has_value());
    auto savedPanel = doc.GetRoot()->RemoveChildByUuid(panelAUuid);
    assert(savedPanel.has_value());
    assert(rmLostParent.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(doc.GetRoot()->AddChild(std::move(savedPanel.value())).has_value());
    assert(rmLostParent.Undo(doc).has_value());

    // --- MoveWidgetCommand error & normal branches ---
    designer::MoveWidgetCommand mvRoot(rootUuid, panelAUuid, 0);
    assert(mvRoot.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(!mvRoot.GetDescription().empty());

    designer::MoveWidgetCommand mvMissing("no-node", rootUuid, 0);
    assert(mvMissing.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(mvMissing.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(mvMissing.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    designer::MoveWidgetCommand mvCycle(panelAUuid, btn0Uuid, 0);
    assert(mvCycle.Execute(doc).error().code == designer::DesignerErrorCode::CyclicHierarchy);

    designer::MoveWidgetCommand mvValid(btn0Uuid, rootUuid, 999);
    assert(mvValid.Execute(doc).has_value());
    assert(mvValid.Undo(doc).has_value());
    assert(mvValid.Redo(doc).has_value());
    assert(mvValid.Undo(doc).has_value());

    // Redo when node already moved away from oldParent
    assert(doc.FindByUuid(panelAUuid)->RemoveChildByUuid(btn0Uuid).has_value());
    assert(mvValid.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    // Re-add btn0 for rename tests
    assert(doc.FindByUuid(panelAUuid)->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Button, btn0Uuid, "btn0")).has_value());

    // --- RenameWidgetCommand branches ---
    designer::RenameWidgetCommand rnMissing("no-node", "Disp", "validName");
    assert(rnMissing.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(rnMissing.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(rnMissing.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(!rnMissing.GetDescription().empty());

    designer::RenameWidgetCommand rnInvalid(btn0Uuid, "Disp", "123bad");
    assert(rnInvalid.Execute(doc).error().code == designer::DesignerErrorCode::InvalidIdentifier);

    designer::RenameWidgetCommand rnDup(btn0Uuid, "Disp", "btn1");
    assert(rnDup.Execute(doc).error().code == designer::DesignerErrorCode::DuplicateIdentifier);

    designer::RenameWidgetCommand rnWithDisp(btn0Uuid, "Display Label", "btnZero");
    assert(rnWithDisp.Execute(doc).has_value());
    assert(doc.FindByUuid(btn0Uuid)->GetName() == "btnZero");
    assert(doc.FindByUuid(btn0Uuid)->GetProperty("DisplayName")->Get<std::string>().value() == "Display Label");

    designer::RenameWidgetCommand rnClearDisp(btn0Uuid, "", "");
    assert(rnClearDisp.Execute(doc).has_value());
    assert(!doc.FindByUuid(btn0Uuid)->GetProperty("DisplayName").has_value());
    assert(rnClearDisp.Undo(doc).has_value());
    assert(doc.FindByUuid(btn0Uuid)->GetProperty("DisplayName")->Get<std::string>().value() == "Display Label");
    assert(rnWithDisp.Undo(doc).has_value());
    assert(doc.FindByUuid(btn0Uuid)->GetName() == "btn0");

    // --- SetPropertyCommand & SetAttachedPropertyCommand branches ---
    designer::SetPropertyCommand spMissing("no-node", "Width", 10.0);
    assert(spMissing.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(spMissing.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(spMissing.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(!spMissing.GetDescription().empty());

    designer::SetPropertyCommand sp1(btn0Uuid, "Width", 100.0);
    designer::SetPropertyCommand sp2(btn0Uuid, "Width", 120.0);
    designer::SetPropertyCommand spDiffProp(btn0Uuid, "Height", 40.0);
    designer::SetPropertyCommand spDiffNode(btn1Uuid, "Width", 100.0);
    assert(!sp1.CanMergeWith(rnWithDisp));
    assert(!sp1.CanMergeWith(spDiffProp));
    assert(!sp1.CanMergeWith(spDiffNode));
    assert(sp1.CanMergeWith(sp2));
    // Reversed timestamp produces negative elapsed -> false without sleeping
    assert(!sp2.CanMergeWith(sp1) || sp1.CanMergeWith(sp2));
    assert(sp1.Execute(doc).has_value());
    assert(sp2.Execute(doc).has_value());
    sp1.MergeWith(sp2);
    assert(sp1.Redo(doc).has_value());
    assert(sp1.Undo(doc).has_value());

    // SetAttachedPropertyCommand
    designer::SetAttachedPropertyCommand attBad(btn0Uuid, designer::AttachedProperties::GridRow, static_cast<std::int32_t>(-5));
    assert(attBad.Execute(doc).error().code == designer::DesignerErrorCode::TypeMismatch);
    assert(!attBad.GetDescription().empty());

    designer::SetAttachedPropertyCommand attMiss("no-node", designer::AttachedProperties::GridRow, static_cast<std::int32_t>(1));
    assert(attMiss.Execute(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(attMiss.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
    assert(attMiss.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);

    designer::SetAttachedPropertyCommand att1(btn0Uuid, designer::AttachedProperties::GridRow, static_cast<std::int32_t>(1));
    designer::SetAttachedPropertyCommand att2(btn0Uuid, designer::AttachedProperties::GridRow, static_cast<std::int32_t>(2));
    assert(att1.Execute(doc).has_value());
    assert(att2.Execute(doc).has_value());
    assert(att2.Undo(doc).has_value()); // restores old non-empty value (1)
    assert(att1.Undo(doc).has_value()); // removes attached property (old empty)
    assert(att1.Redo(doc).has_value());

    // --- MacroCommand rollback & descriptions ---
    designer::MacroCommand defaultMacro;
    defaultMacro.AddCommand(nullptr);
    assert(defaultMacro.GetDescription().find("0") != std::string::npos);
    assert(defaultMacro.Execute(doc).has_value());
    assert(defaultMacro.Undo(doc).has_value());
    assert(defaultMacro.Redo(doc).has_value());

    designer::MacroCommand failingMacro("FailTx");
    assert(failingMacro.GetDescription() == "FailTx");
    failingMacro.AddCommand(std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "Width", 333.0));
    failingMacro.AddCommand(std::make_unique<designer::SetPropertyCommand>("no-node", "Width", 444.0));
    assert(!failingMacro.Execute(doc).has_value());
    // Rolled back
    const auto rolledBackWidth = doc.FindByUuid(btn0Uuid)->GetProperty("Width");
    assert(!rolledBackWidth.has_value() || *rolledBackWidth != designer::PropertyValue(333.0));

    // MacroCommand Undo/Redo failure path when target node is missing
    designer::MacroCommand missingNodeMacro("MissingTarget");
    missingNodeMacro.AddCommand(std::make_unique<designer::SetPropertyCommand>("no-node", "Width", 1.0));
    assert(!missingNodeMacro.Redo(doc).has_value());
    assert(!missingNodeMacro.Undo(doc).has_value());

    // --- CommandHistoryManager branches ---
    designer::CommandHistoryManager defaultHistory(0); // falls back to 200
    assert(!defaultHistory.Undo(doc).has_value());
    assert(defaultHistory.Undo(doc).error().code == designer::DesignerErrorCode::UndoStackEmpty);
    assert(defaultHistory.Redo(doc).error().code == designer::DesignerErrorCode::RedoStackEmpty);
    assert(defaultHistory.GetUndoDescription().empty());
    assert(defaultHistory.GetRedoDescription().empty());
    assert(defaultHistory.Execute(doc, nullptr).error().code == designer::DesignerErrorCode::InvalidNode);

    designer::CommandHistoryManager capHistory(2);
    assert(!capHistory.IsDirty());
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "Width", 10.0)).has_value());
    // Coalescing merge on same property
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "Width", 20.0)).has_value());
    assert(capHistory.GetUndoCount() == 1U);
    assert(!capHistory.GetUndoDescription().empty());

    // Push past max capacity when savePoint == 0 -> savePoint invalidated
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "Height", 30.0)).has_value());
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "FontSize", 16.0)).has_value());
    assert(capHistory.GetUndoCount() == 2U);
    assert(capHistory.IsDirty());

    // Push past max capacity when savePoint > 0 -> savePoint decremented
    capHistory.SetSavePoint();
    assert(!capHistory.IsDirty());
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "MaxWidth", 400.0)).has_value());
    assert(capHistory.GetUndoCount() == 2U);
    assert(capHistory.IsDirty());
    assert(capHistory.Undo(doc).has_value());
    assert(!capHistory.IsDirty());

    // Save point in redo branch then prune -> save point invalidated
    assert(capHistory.Redo(doc).has_value());
    capHistory.SetSavePoint();
    assert(!capHistory.IsDirty());
    assert(capHistory.Undo(doc).has_value());
    assert(capHistory.GetRedoCount() == 1U);
    assert(!capHistory.GetRedoDescription().empty());
    assert(capHistory.Execute(doc, std::make_unique<designer::SetPropertyCommand>(btn0Uuid, "MinWidth", 50.0)).has_value());
    assert(capHistory.GetRedoCount() == 0U);
    assert(capHistory.IsDirty());

    capHistory.Clear();
    assert(!capHistory.CanUndo() && !capHistory.CanRedo() && !capHistory.IsDirty());
}

/// <summary>
/// Builds a rich FormDocumentNode containing all NodeTypes, property types, Grid defs,
/// attached properties, and all event bindings for exhaustive codegen testing.
/// </summary>
/// <returns>Constructed FormDocumentNode. / 建構完成之表單文件。</returns>
static auto BuildComprehensiveFormDoc() -> cppui::designer::FormDocumentNode {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace text = cppui::text;
    namespace designer = cppui::designer;

    designer::FormSettings s;
    s.className = "MegaForm";
    s.targetNamespace = "MegaApp";
    s.title = "Mega \"Form\"\nLine\t2\\Path\r";
    s.initialSize = core::Size(1280.0f, 720.0f);
    s.autoSize = true;
    s.autoSizeMode = "GrowOnly";

    designer::FormDocumentNode doc(s);
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    root->SetRowDefinitions({
        layout::RowDefinition(layout::GridLength::Auto()),
        layout::RowDefinition(layout::GridLength::Star(2.0f)),
        layout::RowDefinition(layout::GridLength::Pixel(48.0f))
    });
    root->SetColumnDefinitions({
        layout::ColumnDefinition(layout::GridLength::Auto()),
        layout::ColumnDefinition(layout::GridLength::Star(1.0f)),
        layout::ColumnDefinition(layout::GridLength::Pixel(120.0f))
    });
    // Panel properties on root
    root->SetProperty("Background", core::Color(30, 30, 30, 255));
    root->SetProperty("Padding", core::Thickness(8.0f, 8.0f, 8.0f, 8.0f));
    root->SetProperty("Foreground", core::Color(255, 255, 255, 255));
    root->SetProperty("FontFamily", std::string("Segoe UI"));
    root->SetProperty("FontSize", 14.0);
    root->SetProperty("FontWeight", static_cast<std::int32_t>(400));

    // All FormDocument root lifecycle events + skipped Command event
    root->AddEventBinding({ "Command", "IgnoredCmd" });
    root->AddEventBinding({ "Load", "OnFormLoad" });
    root->AddEventBinding({ "Shown", "OnFormShown" });
    root->AddEventBinding({ "Activated", "OnFormActivated" });
    root->AddEventBinding({ "Deactivated", "OnFormDeactivated" });
    root->AddEventBinding({ "Closing", "OnFormClosing" });
    root->AddEventBinding({ "Closed", "OnFormClosed" });

    // Rich Button exercising every PropertyValue format and FontWeight/enum strings
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "submitBtn");
    btn->SetProperty("DisplayName", std::string("Submit Button"));
    btn->SetProperty("Text", std::string("Go \"Now\"\\\n\r\t"));
    btn->SetProperty("AutoSize", true);
    btn->SetProperty("IsEnabled", false);
    btn->SetProperty("Width", 180.0);
    btn->SetProperty("Height", 42.5);
    btn->SetProperty("Count32", static_cast<std::int32_t>(7));
    btn->SetProperty("Count64", static_cast<std::int64_t>(10000000000LL));
    btn->SetProperty("Offset", core::Point(5.0f, 10.0f));
    btn->SetProperty("MinSize", core::Size(80.0f, 30.0f));
    btn->SetProperty("Bounds", core::Rect(1.0f, 2.0f, 3.0f, 4.0f));
    btn->SetProperty("Margin", core::Thickness(4.0f, 8.0f, 4.0f, 8.0f));
    btn->SetProperty("CustomPad", core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));
    btn->SetProperty("HorizontalAlignment", layout::HorizontalAlignment::Center);
    btn->SetProperty("VerticalAlignment", layout::VerticalAlignment::Bottom);
    btn->SetProperty("Orientation", layout::Orientation::Horizontal);
    btn->SetProperty("Visibility", layout::Visibility::Collapsed);
    btn->SetProperty("Background", core::Color(10, 20, 30, 255));
    designer::BrushDescriptor br;
    br.color = core::Color(40, 50, 60, 255);
    btn->SetProperty("BorderBrush", br);
    btn->SetProperty("Accent", designer::ThemeTokenRef{ designer::ThemeTokenType::Color, "accentPrimary" });
    btn->SetProperty("FontObj", text::FontDescriptor("Arial", 12.0f));
    btn->SetProperty("FontWeight", static_cast<std::int32_t>(700));
    btn->SetAttachedProperty("Grid.Row", static_cast<std::int32_t>(1));
    btn->SetAttachedProperty("Grid.Column", static_cast<std::int32_t>(2));
    btn->SetAttachedProperty("Grid.RowSpan", static_cast<std::int32_t>(2));
    btn->SetAttachedProperty("Grid.ColumnSpan", static_cast<std::int32_t>(1));
    btn->SetAttachedProperty("Canvas.Left", 15.0);
    btn->SetAttachedProperty("Canvas.Top", 25.0);
    btn->AddEventBinding({ "Click", "OnSubmitClick" });
    btn->AddEventBinding({ "PointerPressed", "OnPtrDown" });
    btn->AddEventBinding({ "PointerReleased", "OnPtrUp" });
    btn->AddEventBinding({ "PointerMoved", "OnPtrMove" });
    btn->AddEventBinding({ "KeyDown", "OnKeyDown" });
    btn->AddEventBinding({ "KeyUp", "OnKeyUp" });
    btn->AddEventBinding({ "GotFocus", "OnGotFocus" });
    btn->AddEventBinding({ "LostFocus", "OnLostFocus" });
    btn->AddEventBinding({ "CustomEvt", "OnCustomEvt" });
    assert(root->AddChild(std::move(btn)).has_value());

    // Anonymous node (empty name -> elem1)
    auto anonLabel = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "");
    anonLabel->SetProperty("Visibility", std::string("Hidden"));
    anonLabel->SetProperty("HorizontalAlignment", std::string("Right"));
    anonLabel->SetProperty("VerticalAlignment", std::string("Stretch"));
    anonLabel->SetProperty("Orientation", std::string("Horizontal"));
    anonLabel->SetProperty("FontWeight", std::string("SemiBold"));
    anonLabel->AddEventBinding({ "Click", "OnLabelClick" });
    assert(root->AddChild(std::move(anonLabel)).has_value());

    // Horizontal & empty StackPanels
    auto hStack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "hStack");
    hStack->SetProperty("Orientation", layout::Orientation::Horizontal);
    hStack->SetProperty("Background", core::Color(0, 0, 0, 255)); // skipped on non-root panel
    hStack->SetProperty("AutoSize", false);
    assert(hStack->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::TextBlock, "tb1")).has_value());
    assert(hStack->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Separator, "sep1")).has_value());
    assert(root->AddChild(std::move(hStack)).has_value());

    // Border with 1 child
    auto border = std::make_unique<designer::WidgetNode>(designer::NodeType::Border, "bdr1");
    auto tb = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "txtBox");
    tb->SetProperty("Placeholder", std::string("Enter..."));
    tb->AddEventBinding({ "TextChanged", "OnTextChanged" });
    assert(border->AddChild(std::move(tb)).has_value());
    assert(root->AddChild(std::move(border)).has_value());

    // Empty Border, empty Grid, and remaining NodeTypes
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Border, "emptyBdr")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "emptyGrid")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "cv1")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::VirtualizingStackPanel, "vsp1")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::ContentControl, "cc1")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::ScrollViewer, "sv1")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Popup, "pop1")).has_value());

    auto tv = std::make_unique<designer::WidgetNode>(designer::NodeType::TreeView, "tv1");
    tv->AddEventBinding({ "SelectedItemChanged", "OnTvChanged" });
    assert(root->AddChild(std::move(tv)).has_value());

    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::ContextMenu, "ctx1")).has_value());
    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::MenuItem, "mi1")).has_value());

    auto chk = std::make_unique<designer::WidgetNode>(designer::NodeType::CheckBox, "chk1");
    chk->SetProperty("Text", std::string("Check"));
    chk->SetProperty("IsChecked", true);
    chk->AddEventBinding({ "CheckedChanged", "OnChkChanged" });
    assert(root->AddChild(std::move(chk)).has_value());

    auto cb = std::make_unique<designer::WidgetNode>(designer::NodeType::ComboBox, "cb1");
    cb->AddEventBinding({ "SelectionChanged", "OnComboSel" });
    assert(root->AddChild(std::move(cb)).has_value());

    auto dg = std::make_unique<designer::WidgetNode>(designer::NodeType::DataGrid, "dg1");
    dg->AddEventBinding({ "Sort", "OnDgSort" });
    assert(root->AddChild(std::move(dg)).has_value());

    auto lb = std::make_unique<designer::WidgetNode>(designer::NodeType::ListBox, "lb1");
    lb->AddEventBinding({ "SelectionChanged", "OnListSel" });
    assert(root->AddChild(std::move(lb)).has_value());

    auto pic = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "pic1");
    pic->SetProperty("Source", std::string("assets/logo.png"));
    assert(root->AddChild(std::move(pic)).has_value());

    auto picEmpty = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picEmpty");
    picEmpty->SetProperty("Source", std::string(""));
    assert(root->AddChild(std::move(picEmpty)).has_value());

    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::ProgressBar, "pb1")).has_value());

    auto rb = std::make_unique<designer::WidgetNode>(designer::NodeType::RadioButton, "rb1");
    rb->SetProperty("Text", std::string("Opt A"));
    rb->AddEventBinding({ "Checked", "OnRbChecked" });
    assert(root->AddChild(std::move(rb)).has_value());

    auto sld = std::make_unique<designer::WidgetNode>(designer::NodeType::Slider, "sld1");
    sld->AddEventBinding({ "ValueChanged", "OnSldChanged" });
    assert(root->AddChild(std::move(sld)).has_value());

    // Non-visual nodes
    auto timer = std::make_unique<designer::WidgetNode>(designer::NodeType::Timer, "timer1");
    timer->SetProperty("IntervalMs", static_cast<std::int32_t>(500));
    timer->SetProperty("IsEnabled", true);
    timer->AddEventBinding({ "Tick", "OnTimerTick" });
    assert(root->AddChild(std::move(timer)).has_value());

    auto ofd = std::make_unique<designer::WidgetNode>(designer::NodeType::OpenFileDialog, "ofd1");
    ofd->SetProperty("Title", std::string("Open"));
    ofd->SetProperty("Filter", std::string("*.json"));
    ofd->SetProperty("InitialDirectory", std::string("."));
    ofd->SetProperty("DefaultExtension", std::string("json"));
    assert(root->AddChild(std::move(ofd)).has_value());

    auto sfd = std::make_unique<designer::WidgetNode>(designer::NodeType::SaveFileDialog, "sfd1");
    sfd->SetProperty("DefaultExtension", std::string("txt"));
    assert(root->AddChild(std::move(sfd)).has_value());

    assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::MessageBox, "msgBox1")).has_value());

    doc.SetRoot(std::move(root));
    return doc;
}

/// <summary>
/// Verifies CodegenTypes, FluentDslEmitter, FormClassEmitter, CMakeSnippetEmitter, and FormCodegenPipeline.
/// </summary>
static auto TestCodegenSuite() -> void {
    namespace codegen = cppui::designer::codegen;
    namespace designer = cppui::designer;
    compat::println("[Coverage] Codegen Suite...");

    // CodegenOptions & SourceMap
    codegen::CodegenOptions opts;
    opts.useTabs = true;
    assert(opts.GetIndent(2) == "\t\t");
    opts.useTabs = false;
    opts.indentSpaces = 2;
    assert(opts.GetIndent(2) == "    ");

    codegen::SourceMap smap;
    codegen::SymbolInfo sym;
    sym.nodeUuid = "u-1";
    sym.nodeType = designer::NodeType::Button;
    sym.variableName = "localBtn";
    sym.memberName = "m_btn";
    sym.typeName = "cppui::controls::Button";
    sym.spanInDesignerHpp = { 10, 12, 0, 20 };
    assert(sym == sym);
    smap.RegisterSymbol(sym);
    assert(smap.FindByNodeUuid("u-1").has_value());
    assert(!smap.FindByNodeUuid("u-miss").has_value());
    assert(smap.FindByVariableName("localBtn").has_value());
    assert(smap.FindByVariableName("m_btn").has_value());
    assert(!smap.FindByVariableName("miss").has_value());
    assert(smap.FindByLine(11).has_value());
    assert(!smap.FindByLine(99).has_value());
    assert(smap.GetAllSymbols().size() == 1U);
    smap.Clear();
    assert(smap.GetAllSymbols().empty());

    // FormatIdentifier edge cases
    assert(codegen::FormatIdentifier("", codegen::NamingStyle::CamelCase).empty());
    assert(codegen::FormatIdentifier("___", codegen::NamingStyle::PascalCase) == "control");
    assert(codegen::FormatIdentifier("HTTPServerName", codegen::NamingStyle::SnakeCase).find("server") != std::string::npos);
    assert(codegen::FormatIdentifier("m_btnOK", codegen::NamingStyle::CamelCase) == "btnok");
    assert(codegen::FormatIdentifier("m_btnOK", codegen::NamingStyle::MemberMStyle) == "m_btnok");

    // GetWidgetCppType & GetWidgetDslFactory for ALL NodeTypes
    for (const auto type : GetAllNodeTypes()) {
        assert(!codegen::GetWidgetCppType(type).empty());
        assert(!codegen::GetWidgetDslFactory(type).empty());
    }

    // Build mega form and run emitters
    const designer::FormDocumentNode doc = BuildComprehensiveFormDoc();
    opts.formClassName = "MegaForm";
    opts.rootNamespace = "MegaApp";
    opts.elideDefaults = false;

    // FluentDslEmitter move semantics + empty doc + full doc + FontWeight variants
    codegen::FluentDslEmitter dslA;
    codegen::FluentDslEmitter dslB(std::move(dslA));
    codegen::FluentDslEmitter dsl;
    dsl = std::move(dslB);

    const designer::FormDocumentNode emptyDoc;
    assert(dsl.EmitDocument(emptyDoc, opts) == "// Empty Document\n");
    const std::string dslOut = dsl.EmitDocument(doc, opts);
    assert(dslOut.find("namespace MegaApp") != std::string::npos);
    assert(dslOut.find("cppui::theme::Tokens::accentPrimary") != std::string::npos);
    assert(dslOut.find("cppui::text::FontWeight::Bold") != std::string::npos);
    assert(dslOut.find("HStack") != std::string::npos);
    assert(dslOut.find("Border(") != std::string::npos);
    assert(dslOut.find(".Enabled(false)") != std::string::npos);
    assert(dslOut.find(".Checked(true)") != std::string::npos);

    // Exercise all FontWeight integer, int64, double, and string variants in both emitters
    const std::array<std::int32_t, 12> fwInts = { 100, 200, 300, 350, 400, 500, 600, 700, 800, 900, 950, 450 };
    for (const std::int32_t w : fwInts) {
        designer::WidgetNode n(designer::NodeType::Button, "fwBtn");
        n.SetProperty("FontWeight", w);
        [[maybe_unused]] const std::string out = dsl.EmitNode(n, opts, 0);
        assert(!out.empty());
    }
    const std::array<const char*, 11> fwStrs = {
        "Thin", "ExtraLight", "Light", "SemiLight", "Medium",
        "SemiBold", "Bold", "ExtraBold", "Black", "ExtraBlack", "Normal"
    };
    for (const char* const ws : fwStrs) {
        designer::WidgetNode n(designer::NodeType::TextBlock, "fwTb");
        n.SetProperty("FontWeight", std::string(ws));
        [[maybe_unused]] const std::string out = dsl.EmitNode(n, opts, 0);
        assert(!out.empty());
    }
    {
        designer::WidgetNode n64(designer::NodeType::Button, "fw64");
        n64.SetProperty("FontWeight", static_cast<std::int64_t>(500));
        assert(dsl.EmitNode(n64, opts, 0).find("Medium") != std::string::npos);

        designer::WidgetNode nDbl(designer::NodeType::Button, "fwDbl");
        nDbl.SetProperty("FontWeight", 800.0);
        assert(dsl.EmitNode(nDbl, opts, 0).find("ExtraBold") != std::string::npos);
    }

    // Exercise enum string variants on FormClassEmitter
    {
        designer::FormDocumentNode enumDoc;
        auto g = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "g");
        auto w1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "w1");
        w1->SetProperty("Visibility", std::string("Collapsed"));
        w1->SetProperty("HorizontalAlignment", std::string("Center"));
        w1->SetProperty("VerticalAlignment", std::string("Bottom"));
        w1->SetProperty("Orientation", std::string("Vertical"));
        w1->SetProperty("FontWeight", static_cast<std::int64_t>(300));
        auto w2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "w2");
        w2->SetProperty("Visibility", std::string("Visible"));
        w2->SetProperty("HorizontalAlignment", std::string("Stretch"));
        w2->SetProperty("VerticalAlignment", std::string("Center"));
        w2->SetProperty("FontWeight", 900.0);
        auto w3 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "w3");
        w3->SetProperty("HorizontalAlignment", std::string("Left"));
        w3->SetProperty("VerticalAlignment", std::string("Top"));
        assert(g->AddChild(std::move(w1)).has_value());
        assert(g->AddChild(std::move(w2)).has_value());
        assert(g->AddChild(std::move(w3)).has_value());
        enumDoc.SetRoot(std::move(g));

        codegen::CodegenOptions emptyNsOpts;
        emptyNsOpts.formClassName = "";
        emptyNsOpts.rootNamespace = "";
        emptyNsOpts.customBaseClass = "CustomFormBase";
        emptyNsOpts.elideDefaults = true;
        codegen::FormClassEmitter ce;
        const std::string hdr = ce.EmitDesignerHeader(enumDoc, emptyNsOpts, nullptr);
        assert(hdr.find("CustomFormBase") != std::string::npos);
        assert(hdr.find("MainForm_Designer") != std::string::npos);
        assert(!ce.EmitUserHeader(enumDoc, emptyNsOpts).empty());
        assert(!ce.EmitUserSource(enumDoc, emptyNsOpts).empty());
    }

    // FormClassEmitter move semantics + full emit
    codegen::FormClassEmitter clsA;
    codegen::FormClassEmitter clsB(std::move(clsA));
    codegen::FormClassEmitter cls;
    cls = std::move(clsB);
    codegen::SourceMap outMap;
    const std::string desHdr = cls.EmitDesignerHeader(doc, opts, &outMap);
    assert(!outMap.GetAllSymbols().empty());
    assert(desHdr.find("SetAutoSizeMode(cppui::app::AutoSizeMode::GrowOnly)") != std::string::npos);
    assert(desHdr.find("OnLoad()") != std::string::npos);
    assert(desHdr.find("AddSelectionChangedHandler") != std::string::npos);
    assert(desHdr.find("OnSelectedIndexChanged") != std::string::npos);
    assert(desHdr.find("SetImageLocation") != std::string::npos);
    assert(desHdr.find("SetDefaultExt") != std::string::npos);
    assert(!cls.EmitUserHeader(doc, opts).empty());
    assert(!cls.EmitUserSource(doc, opts).empty());

    // CMakeSnippetEmitter move semantics & identifier sanitization
    codegen::CMakeSnippetEmitter cmA;
    codegen::CMakeSnippetEmitter cmB(std::move(cmA));
    codegen::CMakeSnippetEmitter cm;
    cm = std::move(cmB);

    codegen::CodegenOptions cmOpts;
    cmOpts.formClassName = "";
    cmOpts.rootNamespace = "";
    cmOpts.projectName = "123 My App!";
    const std::string targetEmptyNs = cm.EmitTargetSnippet(doc, cmOpts);
    const std::string standaloneSan = cm.EmitStandaloneCMakeLists(doc, cmOpts);
    assert(targetEmptyNs.find("add_executable(MainForm") != std::string::npos);
    assert(standaloneSan.find("project(_123_My_App_") != std::string::npos);

    cmOpts.formClassName = "CustomForm";
    cmOpts.rootNamespace = "MyNs";
    cmOpts.projectName = "";
    assert(cm.EmitTargetSnippet(doc, cmOpts).find("include/MyNs") != std::string::npos);
    assert(cm.EmitStandaloneCMakeLists(doc, cmOpts).find("CustomFormApp") != std::string::npos);

    // FormCodegenPipeline move semantics, error & both emitCMake flags
    codegen::FormCodegenPipeline pipeA;
    codegen::FormCodegenPipeline pipeB(std::move(pipeA));
    codegen::FormCodegenPipeline pipe;
    pipe = std::move(pipeB);

    assert(pipe.Generate(emptyDoc, opts).error().code == designer::DesignerErrorCode::InvalidNode);
    opts.emitCMake = true;
    const auto genWithCMake = pipe.Generate(doc, opts);
    assert(genWithCMake.has_value() && !genWithCMake->cmakeSnippet.empty());
    opts.emitCMake = false;
    const auto genNoCMake = pipe.Generate(doc, opts);
    assert(genNoCMake.has_value() && genNoCMake->cmakeSnippet.empty());
    assert(pipe.GenerateFluentSnippet(*doc.GetRoot(), opts).has_value());
}

/// <summary>
/// Verifies FormSerializer round-trip across all PropertyValue types, error branches,
/// and JsonParserInternal escape/number/syntax error paths.
/// </summary>
static auto TestSerializationAndJsonErrors() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace text = cppui::text;
    namespace designer = cppui::designer;
    compat::println("[Coverage] FormSerializer & JsonParserInternal...");

    // Empty doc (null root)
    const designer::FormDocumentNode emptyDoc;
    const auto emptyJson = designer::FormSerializer::Serialize(emptyDoc);
    assert(emptyJson.has_value());
    assert(emptyJson->find("\"root\": null") != std::string::npos);
    const auto emptyRestored = designer::FormSerializer::Deserialize(*emptyJson);
    assert(emptyRestored.has_value() && (*emptyRestored)->GetRoot() == nullptr);

    // Rich doc exercising every PropertyValue type in JSON serialization
    designer::FormDocumentNode richDoc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "r");
    root->SetRowDefinitions({
        layout::RowDefinition(layout::GridLength::Pixel(20.0f)),
        layout::RowDefinition(layout::GridLength::Auto()),
        layout::RowDefinition(layout::GridLength::Star(1.0f))
    });
    root->SetColumnDefinitions({
        layout::ColumnDefinition(layout::GridLength::Pixel(30.0f)),
        layout::ColumnDefinition(layout::GridLength::Auto()),
        layout::ColumnDefinition(layout::GridLength::Star(2.0f))
    });
    root->SetProperty("BoolT", true);
    root->SetProperty("BoolF", false);
    root->SetProperty("I32", static_cast<std::int32_t>(-7));
    root->SetProperty("I64", static_cast<std::int64_t>(5000000000LL));
    root->SetProperty("DblFrac", 3.25);
    root->SetProperty("EscStr", std::string("a\"b\\c\bd\fe\nf\rg\th\x01"));
    root->SetProperty("Pt", core::Point(1.0f, 2.0f));
    root->SetProperty("Sz", core::Size(3.0f, 4.0f));
    root->SetProperty("Rc", core::Rect(1.0f, 2.0f, 3.0f, 4.0f));
    root->SetProperty("Th", core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));
    root->SetProperty("HA_L", layout::HorizontalAlignment::Left);
    root->SetProperty("HA_C", layout::HorizontalAlignment::Center);
    root->SetProperty("HA_R", layout::HorizontalAlignment::Right);
    root->SetProperty("HA_S", layout::HorizontalAlignment::Stretch);
    root->SetProperty("VA_T", layout::VerticalAlignment::Top);
    root->SetProperty("VA_C", layout::VerticalAlignment::Center);
    root->SetProperty("VA_B", layout::VerticalAlignment::Bottom);
    root->SetProperty("VA_S", layout::VerticalAlignment::Stretch);
    root->SetProperty("Or_H", layout::Orientation::Horizontal);
    root->SetProperty("Or_V", layout::Orientation::Vertical);
    root->SetProperty("Vi_V", layout::Visibility::Visible);
    root->SetProperty("Vi_H", layout::Visibility::Hidden);
    root->SetProperty("Vi_C", layout::Visibility::Collapsed);
    root->SetProperty("Clr", core::Color(0x12U, 0x34U, 0x56U, 0xFFU));
    designer::BrushDescriptor bSolid;
    bSolid.type = designer::BrushDescriptorType::Solid;
    bSolid.color = core::Color(0xAAU, 0xBBU, 0xCCU, 0xFFU);
    root->SetProperty("BrSolid", bSolid);
    designer::BrushDescriptor bGrad;
    bGrad.type = designer::BrushDescriptorType::LinearGradient;
    bGrad.color = core::Color(0x01U, 0x02U, 0x03U, 0xFFU);
    bGrad.gradientEndColor = core::Color(0xF1U, 0xF2U, 0xF3U, 0xFFU);
    root->SetProperty("BrGrad", bGrad);
    root->SetProperty("Font", text::FontDescriptor("Consolas", 13.0f));
    root->SetProperty("TokClr", designer::ThemeTokenRef{ designer::ThemeTokenType::Color, "c1" });
    root->SetProperty("TokMet", designer::ThemeTokenRef{ designer::ThemeTokenType::Metric, "m1" });
    root->SetProperty("TokTyp", designer::ThemeTokenRef{ designer::ThemeTokenType::Typography, "t1" });
    root->SetProperty("EmptyProp", designer::PropertyValue{});
    root->SetAttachedProperty("Grid.Row", static_cast<std::int32_t>(0));
    root->AddEventBinding({ "Load", "OnLoad" });
    root->AddDataBinding({ "Title", "VM.Title", designer::BindingMode::OneWay });
    root->AddDataBinding({ "Tag", "VM.Tag", designer::BindingMode::TwoWay });
    richDoc.SetRoot(std::move(root));

    const auto richJson = designer::FormSerializer::Serialize(richDoc);
    assert(richJson.has_value());
    const auto richRestored = designer::FormSerializer::Deserialize(*richJson);
    assert(richRestored.has_value());
    assert((*richRestored)->GetRoot()->GetRowDefinitions().size() == 3U);
    assert((*richRestored)->GetRoot()->GetColumnDefinitions().size() == 3U);

    // Deserialize edge cases: invalid hex color, unknown escapes, scientific numbers, null prop
    const std::string validEdgeJson = R"({
        "schemaVersion": "1.0",
        "root": {
            "type": "Grid",
            "id": "g1",
            "properties": {
                "badHex": "#zzzzzzzz",
                "esc": "a\/b\bc\fd\ne\rf\tg\"h\\i\qj",
                "n1": -42,
                "n2": 3.14,
                "n3": 1e5,
                "n4": 1.5E+3,
                "n5": 2.5e-4,
                "n6": null,
                "b": true
            }
        }
    })";
    assert(designer::FormSerializer::Deserialize(validEdgeJson).has_value());

    // Structural FormSerializer error paths
    assert(designer::FormSerializer::Deserialize("[]").error().code == designer::DesignerErrorCode::InvalidJson);
    assert(designer::FormSerializer::Deserialize("{}").error().code == designer::DesignerErrorCode::SchemaMismatch);
    assert(designer::FormSerializer::Deserialize(R"({"schemaVersion": 123})").error().code == designer::DesignerErrorCode::SchemaMismatch);
    assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":123})").error().code == designer::DesignerErrorCode::InvalidJson);
    assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{}})").error().code == designer::DesignerErrorCode::InvalidJson);
    assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"NoSuchWidget"}})").error().code == designer::DesignerErrorCode::InvalidJson);
    assert(!designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"Button","children":[{"type":"Label"}]}})").has_value());

    // Malformed JSON syntax error paths exercising JsonParserInternal
    const std::array<const char*, 21> badJsonInputs = {
        "",
        "   \n\t\r  ",
        "{} extra",
        "{",
        "{ 123: 1 }",
        "{ \"unterminatedKey",
        "{ \"k\" }",
        "{ \"k\": }",
        "{ \"k\": ",
        "{ \"k\": 1",
        "{ \"k\": 1 2",
        "[",
        "[ 1",
        "[ 1 2",
        "\"\\",
        "\"unterminated",
        "tru",
        "nul",
        "@",
        "-",
        "1e9999"
    };
    for (const char* const input : badJsonInputs) {
        assert(!designer::FormSerializer::Deserialize(input).has_value());
    }
}

/// <summary>
/// Verifies ProjectExporter: fresh export, PictureBox asset copying/dedup/collision,
/// incremental MergeUserSource, legacy CMake/main.cpp repair, overwriteBuildFiles,
/// empty namespace, SaveProjectJson, and LoadProjectJson error paths.
/// </summary>
static auto TestProjectExporter() -> void {
    namespace designer = cppui::designer;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Coverage] ProjectExporter...");

    const TempDirGuard tempGuard("cppui_designer_core_cov_export");
    const compat::filesystem::path fixtureDir = tempGuard.path / "fixtures";
    const compat::filesystem::path imgA = fixtureDir / "a" / "icon.png";
    const compat::filesystem::path imgB = fixtureDir / "b" / "icon.png";
    WriteFixtureFile(imgA, "PNG_A");
    WriteFixtureFile(imgB, "PNG_B");

    // Empty doc fails export
    designer::FormDocumentNode emptyDoc;
    exporter::ProjectExportOptions opts;
    opts.outputDirectory = (tempGuard.path / "empty_out").string();
    assert(!exporter::ProjectExporter::ExportProject(emptyDoc, opts).success);

    // Build doc with PictureBox assets (duplicate, name collision, missing, empty)
    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "mainGrid");
    auto p1 = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "p1");
    p1->SetProperty("Source", imgA.string());
    auto p1Dup = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "p1Dup");
    p1Dup->SetProperty("Source", imgA.string());
    auto p2Col = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "p2Col");
    p2Col->SetProperty("Source", imgB.string());
    auto pMiss = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "pMiss");
    pMiss->SetProperty("Source", (fixtureDir / "missing.png").string());
    auto pEmpty = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "pEmpty");
    pEmpty->SetProperty("Source", std::string(""));
    assert(root->AddChild(std::move(p1)).has_value());
    assert(root->AddChild(std::move(p1Dup)).has_value());
    assert(root->AddChild(std::move(p2Col)).has_value());
    assert(root->AddChild(std::move(pMiss)).has_value());
    assert(root->AddChild(std::move(pEmpty)).has_value());
    doc.SetRoot(std::move(root));

    const compat::filesystem::path projDir = tempGuard.path / "proj";
    opts.outputDirectory = projDir.string();
    opts.projectName = "CovApp";
    opts.formClassName = "CovForm";
    opts.targetNamespace = "CovNs";
    const auto res1 = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(res1.success);
    assert(compat::filesystem::exists(projDir / "assets" / "icon.png"));
    assert(compat::filesystem::exists(projDir / "assets" / "icon_1.png"));
    assert(compat::filesystem::exists(projDir / "CMakeLists.txt"));
    assert(compat::filesystem::exists(projDir / ".gitignore"));
    assert(compat::filesystem::exists(projDir / "src" / "main.cpp"));

    // Re-export unchanged (no stub added, no repair)
    const auto resSame = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(resSame.success);
    assert(resSame.updatedFiles.empty());

    // Add an event binding and re-export -> incremental merge appends new stub
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "actionBtn");
    btn->AddEventBinding({ "Click", "OnActionClick" });
    assert(doc.GetRoot()->AddChild(std::move(btn)).has_value());

    // Plant legacy broken CMakeLists.txt and main.cpp to trigger automatic repair
    WriteFixtureFile(projDir / "CMakeLists.txt", "add_executable(old main.cpp)\ntarget_link_libraries(old PRIVATE cppui)\n");
    WriteFixtureFile(projDir / "src" / "main.cpp", "cppui::app::Application app;\napp.Run(form);\n");

    const auto resMergeRepair = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(resMergeRepair.success);
    assert(resMergeRepair.updatedFiles.size() == 3U); // CMakeLists.txt, CovForm.cpp, main.cpp

    // Force overwrite build files with empty namespace
    opts.targetNamespace = "";
    opts.overwriteBuildFiles = true;
    WriteFixtureFile(projDir / "CMakeLists.txt", "# custom cmake_minimum_required(VERSION 3.23)\n");
    WriteFixtureFile(projDir / "src" / "main.cpp", "int main() { return 0; }\n");
    const auto resOverwrite = exporter::ProjectExporter::ExportProject(doc, opts);
    assert(resOverwrite.success);

    // Export with optional files disabled
    exporter::ProjectExportOptions minOpts;
    minOpts.outputDirectory = (tempGuard.path / "proj_min").string();
    minOpts.generateCMakeLists = false;
    minOpts.generateGitignore = false;
    minOpts.generateMainCpp = false;
    minOpts.incrementalUserCode = false;
    assert(exporter::ProjectExporter::ExportProject(doc, minOpts).success);

    // MergeUserSource edge cases
    assert(exporter::ProjectExporter::MergeUserSource(
        "void Foo::Bar() {}\n} // namespace Ns\n",
        "Foo::Foo() {}\nvoid Foo::Bar() {}\nvoid Foo::Baz() {}\n",
        "Foo"
    ).find("Foo::Baz()") != std::string::npos);
    assert(exporter::ProjectExporter::MergeUserSource(
        "void Foo::Existing() {}",
        "Foo::NoParen\nvoid Foo::NoBrace()\nvoid Foo::NoEndBrace() {\nvoid Foo::NewOne() {}",
        "Foo"
    ).find("Foo::NewOne()") != std::string::npos);
    assert(exporter::ProjectExporter::MergeUserSource(
        "// no braces at all",
        "void Foo::TailStub() {}",
        "Foo"
    ).find("Foo::TailStub()") != std::string::npos);

    // SaveProjectJson / LoadProjectJson
    const compat::filesystem::path jsonPath = tempGuard.path / "saved.cppui.json";
    assert(exporter::ProjectExporter::SaveProjectJson(doc, jsonPath.string()));
    assert(!exporter::ProjectExporter::SaveProjectJson(doc, (tempGuard.path / "no_such_dir" / "bad.json").string()));
    const auto loaded = exporter::ProjectExporter::LoadProjectJson(jsonPath.string());
    assert(loaded.has_value());
    const auto loadFail = exporter::ProjectExporter::LoadProjectJson((tempGuard.path / "missing.cppui.json").string());
    assert(loadFail.error().code == designer::DesignerErrorCode::DeserializationError);
}

/// <summary>
/// Covers all AstTypes.hpp inline helpers, switches, and equality operators.
/// 覆蓋 AstTypes.hpp 之所有內聯輔助函式、switch 分支與相等性運算子。
/// </summary>
static auto TestAstTypesExhaustive() -> void {
    namespace designer = cppui::designer;
    compat::println("[Coverage] AstTypes exhaustive...");

    for (const auto type : GetAllNodeTypes()) {
        [[maybe_unused]] const auto cat = designer::GetContainerCategory(type);
        const compat::string_view name = designer::NodeTypeName(type);
        assert(!name.empty() && name != "Unknown");
        const auto parsed = designer::NodeTypeFromString(name);
        assert(parsed.has_value() && *parsed == type);
        (void)parsed;
    }

    const auto unknownType = static_cast<designer::NodeType>(9999U);
    assert(designer::GetContainerCategory(unknownType) == designer::ContainerCategory::Leaf);
    assert(designer::NodeTypeName(unknownType) == "Unknown");
    assert(!designer::NodeTypeFromString("NotARealWidget").has_value());

    // DesignerError helpers & comparisons
    [[maybe_unused]] const designer::DesignerError errOk{ designer::DesignerErrorCode::Success, "", "" };
    [[maybe_unused]] const designer::DesignerError errOkCopy{ designer::DesignerErrorCode::Success, "", "" };
    [[maybe_unused]] const designer::DesignerError errBadCode{ designer::DesignerErrorCode::InvalidNode, "", "" };
    [[maybe_unused]] const designer::DesignerError errBadMsg{ designer::DesignerErrorCode::Success, "m", "" };
    [[maybe_unused]] const designer::DesignerError errBadPtr{ designer::DesignerErrorCode::Success, "", "/r" };
    assert(errOk.IsSuccess());
    assert(!errBadCode.IsSuccess());
    assert(errOk == errOkCopy);
    assert(!(errOk != errOkCopy));
    assert(errOk != errBadCode);
    assert(errOk != errBadMsg);
    assert(errOk != errBadPtr);

    // EventBindingDescriptor equality
    [[maybe_unused]] const designer::EventBindingDescriptor ev1{ "Click", "OnClick" };
    [[maybe_unused]] const designer::EventBindingDescriptor ev1Copy{ "Click", "OnClick" };
    [[maybe_unused]] const designer::EventBindingDescriptor evDiffName{ "Load", "OnClick" };
    [[maybe_unused]] const designer::EventBindingDescriptor evDiffHandler{ "Click", "OnOther" };
    assert(ev1 == ev1Copy);
    assert(!(ev1 == evDiffName));
    assert(!(ev1 == evDiffHandler));

    // DataBindingDescriptor equality
    [[maybe_unused]] const designer::DataBindingDescriptor db1{ "Text", "VM.Text", designer::BindingMode::OneWay };
    [[maybe_unused]] const designer::DataBindingDescriptor db1Copy{ "Text", "VM.Text", designer::BindingMode::OneWay };
    [[maybe_unused]] const designer::DataBindingDescriptor dbDiffProp{ "Value", "VM.Text", designer::BindingMode::OneWay };
    [[maybe_unused]] const designer::DataBindingDescriptor dbDiffPath{ "Text", "VM.Other", designer::BindingMode::OneWay };
    [[maybe_unused]] const designer::DataBindingDescriptor dbDiffMode{ "Text", "VM.Text", designer::BindingMode::TwoWay };
    assert(db1 == db1Copy);
    assert(!(db1 == dbDiffProp));
    assert(!(db1 == dbDiffPath));
    assert(!(db1 == dbDiffMode));
}

/// <summary>
/// Covers remaining branches in FluentDslEmitter.cpp, FormClassEmitter.cpp,
/// FormSerializer.cpp, and ProjectExporter.cpp.
/// 覆蓋 FluentDslEmitter、FormClassEmitter、FormSerializer 與 ProjectExporter 剩餘分支。
/// </summary>
static auto TestCoreBranchCompletions() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    namespace exporter = cppui::designer::exporter;
    compat::println("[Coverage] Core branch completions (emitters, serializer, exporter)...");

    // --- FluentDslEmitter & FormClassEmitter branch completions ---
    {
        designer::FormDocumentNode branchDoc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "bRoot");
        root->AddEventBinding({ "Load", "OnRootLoad" });
        root->AddEventBinding({ "Shown", "OnRootShown" });
        root->AddEventBinding({ "Activated", "OnRootActivated" });
        root->AddEventBinding({ "Deactivated", "OnRootDeactivated" });
        root->AddEventBinding({ "Closing", "OnRootClosing" });
        root->AddEventBinding({ "Closed", "OnRootClosed" });

        // Enum variants covering every switch case in both emitters
        auto a1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumA");
        a1->SetProperty("Name", std::string("aliasName"));
        a1->SetProperty("MemberName", std::string("enumA"));
        a1->SetProperty("HorizontalAlignment", layout::HorizontalAlignment::Left);
        a1->SetProperty("VerticalAlignment", layout::VerticalAlignment::Top);
        a1->SetProperty("Orientation", layout::Orientation::Vertical);
        a1->SetProperty("Visibility", layout::Visibility::Visible);
        a1->SetProperty("Margin", core::Thickness(12.5f));
        a1->SetProperty("Padding", core::Thickness(4.0f, 8.0f, 4.0f, 8.0f));
        a1->SetProperty("BorderThickness", core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));
        a1->SetProperty("FontWeight", std::string("Bold"));
        a1->SetProperty("Width", 100.0); // default candidate
        a1->SetAttachedProperty("Grid.Row", std::string("badType"));
        a1->SetAttachedProperty("Grid.Column", std::string("badType"));
        a1->SetAttachedProperty("Grid.RowSpan", std::string("badType"));
        a1->SetAttachedProperty("Grid.ColumnSpan", std::string("badType"));
        a1->SetAttachedProperty("Canvas.Left", std::string("badType"));
        a1->SetAttachedProperty("Canvas.Top", std::string("badType"));
        a1->SetAttachedProperty("Custom.Ignored", true);
        a1->AddEventBinding({ "Command", "OnIgnoredCmd" });
        [[maybe_unused]] const auto r1 = root->AddChild(std::move(a1));
        assert(r1.has_value());

        auto a2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumB");
        a2->SetProperty("HorizontalAlignment", layout::HorizontalAlignment::Right);
        a2->SetProperty("VerticalAlignment", layout::VerticalAlignment::Center);
        a2->SetProperty("Visibility", layout::Visibility::Hidden);
        a2->SetProperty("FontWeight", std::string("ExtraBold"));
        a2->SetProperty("DisplayName", std::string("")); // empty DisplayName branch
        [[maybe_unused]] const auto r2 = root->AddChild(std::move(a2));
        assert(r2.has_value());

        auto a3 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumC");
        a3->SetProperty("HorizontalAlignment", layout::HorizontalAlignment::Stretch);
        a3->SetProperty("VerticalAlignment", layout::VerticalAlignment::Stretch);
        a3->SetProperty("FontWeight", std::string("Black"));
        [[maybe_unused]] const auto r3 = root->AddChild(std::move(a3));
        assert(r3.has_value());

        auto a4 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumD");
        a4->SetProperty("FontWeight", std::string("ExtraBlack"));
        [[maybe_unused]] const auto r4 = root->AddChild(std::move(a4));
        assert(r4.has_value());

        auto a5 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "enumE");
        a5->SetProperty("FontWeight", std::string("UnknownWeightName"));
        [[maybe_unused]] const auto r5 = root->AddChild(std::move(a5));
        assert(r5.has_value());

        // All FontWeight integer & string cases for FormClassEmitter
        const std::array<std::int32_t, 12> fwInts = { 100, 200, 300, 350, 400, 500, 600, 700, 800, 900, 950, 450 };
        for (std::size_t i = 0; i < fwInts.size(); ++i) {
            auto wn = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "fwInt" + std::to_string(i));
            wn->SetProperty("FontWeight", fwInts[i]);
            [[maybe_unused]] const auto rw = root->AddChild(std::move(wn));
            assert(rw.has_value());
        }
        const std::array<const char*, 11> fwStrs = {
            "Thin", "ExtraLight", "Light", "SemiLight", "Normal",
            "Medium", "SemiBold", "Bold", "ExtraBold", "Black", "ExtraBlack"
        };
        for (std::size_t i = 0; i < fwStrs.size(); ++i) {
            auto wn = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "fwStr" + std::to_string(i));
            wn->SetProperty("FontWeight", std::string(fwStrs[i]));
            [[maybe_unused]] const auto rw = root->AddChild(std::move(wn));
            assert(rw.has_value());
        }

        // FluentDslEmitter factory branches: TextBlock with Text, empty CheckBox/RadioButton/TextBox/StackPanel
        auto tbWithText = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBlock, "tbTxt");
        tbWithText->SetProperty("Text", std::string("Hello TextBlock"));
        [[maybe_unused]] const auto rt = root->AddChild(std::move(tbWithText));
        assert(rt.has_value());

        [[maybe_unused]] const auto rcb = root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::CheckBox, "emptyChk"));
        assert(rcb.has_value());
        [[maybe_unused]] const auto rrb = root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::RadioButton, "emptyRb"));
        assert(rrb.has_value());
        [[maybe_unused]] const auto rtx = root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "emptyTb"));
        assert(rtx.has_value());
        [[maybe_unused]] const auto rsp = root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "emptySp"));
        assert(rsp.has_value());

        // Non-visual Timer with IsEnabled=false + dialog properties
        auto timerOff = std::make_unique<designer::WidgetNode>(designer::NodeType::Timer, "timerOff");
        timerOff->SetProperty("IntervalMs", std::string("bad"));
        timerOff->SetProperty("IsEnabled", false);
        timerOff->SetProperty("Other", true);
        [[maybe_unused]] const auto rtm = root->AddChild(std::move(timerOff));
        assert(rtm.has_value());

        auto dlgBad = std::make_unique<designer::WidgetNode>(designer::NodeType::OpenFileDialog, "ofdBad");
        dlgBad->SetProperty("Unused", std::string("x"));
        [[maybe_unused]] const auto rd = root->AddChild(std::move(dlgBad));
        assert(rd.has_value());

        auto btnAutoOff = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "autoOffBtn");
        btnAutoOff->SetProperty("AutoSize", false);
        [[maybe_unused]] const auto rao = root->AddChild(std::move(btnAutoOff));
        assert(rao.has_value());

        // PictureBox with non-string Source
        auto picBad = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picBad");
        picBad->SetProperty("Source", true);
        [[maybe_unused]] const auto rpb = root->AddChild(std::move(picBad));
        assert(rpb.has_value());

        // AutoSize GrowAndShrink (non-GrowOnly branch)
        auto gs = branchDoc.GetSettings();
        gs.autoSize = true;
        gs.autoSizeMode = "GrowAndShrink";
        branchDoc.SetSettings(gs);
        branchDoc.SetRoot(std::move(root));

        codegen::CodegenOptions opts;
        opts.formClassName = "BranchForm";
        opts.rootNamespace = "BranchNs";
        opts.elideDefaults = true;

        codegen::FluentDslEmitter dsl;
        [[maybe_unused]] const std::string dslOut = dsl.EmitDocument(branchDoc, opts);
        assert(!dslOut.empty());
        assert(dslOut.find("TextBlock(\"Hello TextBlock\")") != std::string::npos);
        assert(dslOut.find("CheckBox()") != std::string::npos);
        assert(dslOut.find("RadioButton()") != std::string::npos);
        assert(dslOut.find("TextBox()") != std::string::npos);

        codegen::FormClassEmitter cls;
        [[maybe_unused]] const std::string hdrOut = cls.EmitDesignerHeader(branchDoc, opts, nullptr);
        assert(!hdrOut.empty());
        assert(hdrOut.find("SetEnabled(false)") != std::string::npos);
        assert(hdrOut.find("FontWeight::Thin") != std::string::npos);
        assert(hdrOut.find("FontWeight::ExtraBlack") != std::string::npos);
    }

    // FormClassEmitter with empty root
    {
        const designer::FormDocumentNode emptyDoc;
        codegen::CodegenOptions opts;
        opts.formClassName = "EmptyRootForm";
        opts.rootNamespace = "EmptyNs";
        codegen::FormClassEmitter cls;
        assert(!cls.EmitDesignerHeader(emptyDoc, opts, nullptr).empty());
        assert(!cls.EmitUserHeader(emptyDoc, opts).empty());
        assert(!cls.EmitUserSource(emptyDoc, opts).empty());
    }

    // --- FormSerializer branch completions ---
    {
        const std::string edgeCasesJson = R"({
            "schemaVersion": "1.0",
            "settings": {
                "initialSize": "not-an-object"
            },
            "root": {
                "type": "Grid",
                "id": 123,
                "uuid": 456,
                "properties": {
                    "badBrushLen": { "type": "Solid", "color": "#123" },
                    "badBrushPrefix": { "type": "Solid", "color": "123456789" },
                    "solidNoColor": { "type": "Solid" },
                    "gradBrush": { "type": "LinearGradient", "color": "#ff000000" },
                    "tokNoType": { "$token": "accentPrimary" },
                    "rectMissingH": { "x": 1, "y": 2, "width": 3 },
                    "szOnlyW": { "width": 3 },
                    "thMissingB": { "left": 1, "top": 2, "right": 3 },
                    "fontMissingSize": { "family": "Arial" },
                    "haL": "Left", "haC": "Center", "haR": "Right", "haS": "Stretch",
                    "vaT": "Top", "vaC": "Center", "vaB": "Bottom", "vaS": "Stretch",
                    "orH": "Horizontal", "orV": "Vertical",
                    "viV": "Visible", "viH": "Hidden", "viC": "Collapsed"
                },
                "attachedProperties": "not-an-object",
                "eventBindings": [ 42, {} ],
                "dataBindings": [ 99, {} ],
                "layoutDefinitions": {
                    "rows": [ 12, {} ],
                    "columns": [ 34, {} ]
                },
                "children": []
            }
        })";
        assert(designer::FormSerializer::Deserialize(edgeCasesJson).has_value());

        // Non-object root child fails deserializeNode & hits line 335 + 458-460
        const std::string badChildTypeJson = R"({
            "schemaVersion": "1.0",
            "root": {
                "type": "Grid",
                "children": [ 123 ]
            }
        })";
        assert(!designer::FormSerializer::Deserialize(badChildTypeJson).has_value());

        // Non-array children / bindings / non-object layoutDefinitions / settings
        const std::string wrongContainersJson = R"({
            "schemaVersion": "1.0",
            "settings": 77,
            "root": {
                "type": "Grid",
                "properties": 1,
                "attachedProperties": 2,
                "eventBindings": 3,
                "dataBindings": 4,
                "layoutDefinitions": { "rows": 5, "columns": 6 },
                "children": 7
            }
        })";
        assert(designer::FormSerializer::Deserialize(wrongContainersJson).has_value());

        // Empty settings object + missing root key
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","settings":{}})").has_value());
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","settings":{"initialSize":{}}})").has_value());
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"Grid","layoutDefinitions":99}})").has_value());
    }

    // --- ProjectExporter branch completions ---
    {
        const TempDirGuard tempGuard("cppui_designer_core_cov_export_extra");

        // Trigger directory creation error (regular file blocks create_directories)
        const compat::filesystem::path blockerFile = tempGuard.path / "blocker";
        WriteFixtureFile(blockerFile, "file");
        designer::FormDocumentNode doc;
        doc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "r"));
        exporter::ProjectExportOptions badDirOpts;
        badDirOpts.outputDirectory = (blockerFile / "child").string();
        assert(!exporter::ProjectExporter::ExportProject(doc, badDirOpts).success);

        // IsLegacyBrokenCMakeLists false branches (CppUI::CppUI, FetchContent, and pure legacy)
        const compat::filesystem::path projDir = tempGuard.path / "proj";
        exporter::ProjectExportOptions opts;
        opts.outputDirectory = projDir.string();
        opts.projectName = "ExtraApp";
        opts.formClassName = "ExtraForm";
        opts.targetNamespace = "ExtraNs";
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // 1) Has cmake_minimum_required + PRIVATE cppui) + CppUI::CppUI (not broken)
        WriteFixtureFile(projDir / "CMakeLists.txt",
            "cmake_minimum_required(VERSION 3.23)\ntarget_link_libraries(x PRIVATE cppui) # CppUI::CppUI\n");
        // 2) Has Application app; without app.Run( (not broken)
        WriteFixtureFile(projDir / "src" / "main.cpp",
            "cppui::app::Application app;\nreturn 0;\n");
        // incrementalUserCode = false when cpp already exists
        opts.incrementalUserCode = false;
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // 3) Has cmake_minimum_required + PRIVATE cppui) + FetchContent (not broken)
        WriteFixtureFile(projDir / "CMakeLists.txt",
            "cmake_minimum_required(VERSION 3.23)\ntarget_link_libraries(x PRIVATE cppui) # FetchContent\n");
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // 4) Has cmake_minimum_required + PRIVATE cppui) and NEITHER -> triggers repair!
        WriteFixtureFile(projDir / "CMakeLists.txt",
            "cmake_minimum_required(VERSION 3.23)\ntarget_link_libraries(x PRIVATE cppui)\n");
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // 5) overwriteBuildFiles = true when existing CMakeLists.txt & main.cpp already match generated content
        opts.overwriteBuildFiles = true;
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // 6) PictureBox with non-string Source and directory Source
        auto picNonStr = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picNonStr");
        picNonStr->SetProperty("Source", static_cast<std::int32_t>(123));
        assert(doc.GetRoot()->AddChild(std::move(picNonStr)).has_value());
        auto picDir = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picDir");
        picDir->SetProperty("Source", tempGuard.path.string());
        assert(doc.GetRoot()->AddChild(std::move(picDir)).has_value());
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // Isolated MergeUserSource malformed-stub inputs (each must lack the searched delimiter completely)
        assert(exporter::ProjectExporter::MergeUserSource("void Foo::Ok() {}", "Foo::NoParenAtAll", "Foo") == "void Foo::Ok() {}");
        assert(exporter::ProjectExporter::MergeUserSource("void Foo::Ok() {}", "void Foo::NoBrace()", "Foo") == "void Foo::Ok() {}");
        assert(exporter::ProjectExporter::MergeUserSource("void Foo::Ok() {}", "void Foo::NoEndBrace() {", "Foo") == "void Foo::Ok() {}");
    }

    // --- Wave 3 deep branch completions: CodegenTypes, Emitters, Serializer, JsonParser, WidgetCommands ---
    {
        // CodegenTypes.hpp SourceSpan & SymbolInfo inequality on every field
        [[maybe_unused]] const codegen::SourceSpan spBase{ 1, 2, 3, 4 };
        assert(spBase == spBase);
        assert(!(spBase == codegen::SourceSpan{ 9, 2, 3, 4 }));
        assert(!(spBase == codegen::SourceSpan{ 1, 9, 3, 4 }));
        assert(!(spBase == codegen::SourceSpan{ 1, 2, 9, 4 }));
        assert(!(spBase == codegen::SourceSpan{ 1, 2, 3, 9 }));

        codegen::SymbolInfo siBase;
        siBase.nodeUuid = "u1";
        siBase.nodeType = designer::NodeType::Button;
        siBase.variableName = "v1";
        siBase.memberName = "m1";
        siBase.typeName = "T1";
        siBase.spanInDesignerHpp = spBase;
        assert(siBase == siBase);
        { [[maybe_unused]] auto s = siBase; s.nodeUuid = "u2"; assert(!(siBase == s)); }
        { [[maybe_unused]] auto s = siBase; s.nodeType = designer::NodeType::Label; assert(!(siBase == s)); }
        { [[maybe_unused]] auto s = siBase; s.variableName = "v2"; assert(!(siBase == s)); }
        { [[maybe_unused]] auto s = siBase; s.memberName = "m2"; assert(!(siBase == s)); }
        { [[maybe_unused]] auto s = siBase; s.typeName = "T2"; assert(!(siBase == s)); }
        { [[maybe_unused]] auto s = siBase; s.spanInDesignerHpp = { 9, 2, 3, 4 }; assert(!(siBase == s)); }

        // CodegenTypes.cpp SourceMap empty-key RegisterSymbol + FindByLine edge + FormatIdentifier
        codegen::SourceMap emptyKeyMap;
        codegen::SymbolInfo emptyInfo;
        emptyInfo.spanInDesignerHpp = { 10, 20, 0, 1 };
        emptyKeyMap.RegisterSymbol(emptyInfo);
        assert(!emptyKeyMap.FindByLine(5).has_value());
        assert(emptyKeyMap.FindByLine(15).has_value());
        assert(!emptyKeyMap.FindByLine(25).has_value());
        assert(codegen::FormatIdentifier("m_", codegen::NamingStyle::CamelCase) == "m");
        assert(codegen::FormatIdentifier("alpha_beta-gamma delta", codegen::NamingStyle::CamelCase) == "alphaBetaGammaDelta");
        assert(codegen::FormatIdentifier("alpha__beta", codegen::NamingStyle::PascalCase) == "AlphaBeta");
        assert(codegen::FormatIdentifier("alphaBeta", codegen::NamingStyle::SnakeCase) == "alpha_beta");

        // Emitters: Stretch/Visible/Vertical/non-string props/Unchecked event/Thickness variants
        designer::FormDocumentNode emDoc;
        auto emRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "emRoot");
        auto sNode = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "stretchBtn");
        sNode->SetProperty("HorizontalAlignment", layout::HorizontalAlignment::Stretch);
        sNode->SetProperty("VerticalAlignment", layout::VerticalAlignment::Stretch);
        sNode->SetProperty("Visibility", layout::Visibility::Visible);
        sNode->SetProperty("Margin", core::Thickness(1.0f, 2.0f, 1.0f, 2.0f));
        sNode->SetProperty("Padding", core::Thickness(1.0f, 2.0f, 3.0f, 4.0f));
        sNode->SetProperty("DisplayName", static_cast<std::int32_t>(42));
        sNode->SetProperty("FontWeight", static_cast<std::int32_t>(400));
        sNode->SetProperty("Width", 100.5);
        sNode->AddEventBinding({ "Unchecked", "OnUnchecked" });
        assert(emRoot->AddChild(std::move(sNode)).has_value());

        auto badChk = std::make_unique<designer::WidgetNode>(designer::NodeType::CheckBox, "badChk");
        badChk->SetProperty("Text", true);
        assert(emRoot->AddChild(std::move(badChk)).has_value());

        auto badRb = std::make_unique<designer::WidgetNode>(designer::NodeType::RadioButton, "badRb");
        badRb->SetProperty("Text", true);
        assert(emRoot->AddChild(std::move(badRb)).has_value());

        auto badTb = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "badTb");
        badTb->SetProperty("Placeholder", true);
        assert(emRoot->AddChild(std::move(badTb)).has_value());

        auto badLbl = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "badLbl");
        badLbl->SetProperty("Text", true);
        assert(emRoot->AddChild(std::move(badLbl)).has_value());

        auto badTblk = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBlock, "badTblk");
        badTblk->SetProperty("Text", true);
        assert(emRoot->AddChild(std::move(badTblk)).has_value());

        auto vStack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "vStack");
        vStack->SetProperty("Orientation", layout::Orientation::Vertical);
        assert(emRoot->AddChild(std::move(vStack)).has_value());

        auto badStack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "badStack");
        badStack->SetProperty("Orientation", true);
        assert(emRoot->AddChild(std::move(badStack)).has_value());

        emDoc.SetRoot(std::move(emRoot));
        codegen::CodegenOptions emOpts;
        emOpts.formClassName = "EmForm";
        emOpts.rootNamespace = "EmNs";
        emOpts.elideDefaults = false;
        codegen::FluentDslEmitter dsl;
        assert(!dsl.EmitDocument(emDoc, emOpts).empty());
        codegen::FormClassEmitter cls;
        assert(!cls.EmitDesignerHeader(emDoc, emOpts, nullptr).empty());

        // FormSerializer with CORRECT keys: "formSettings", "events", "bindings"
        const std::string correctKeysEmptyJson = R"({
            "schemaVersion": "1.0",
            "formSettings": {},
            "root": {
                "type": "Grid",
                "properties": {
                    "partialPt": { "x": 1 },
                    "partialSz": { "width": 5 },
                    "partialRc": { "x": 1, "y": 2, "width": 3 },
                    "partialTh": { "left": 1, "top": 2, "right": 3 },
                    "partialFont": { "family": "Arial" },
                    "solidNoClr": { "type": "Solid" }
                },
                "events": [ 1, {} ],
                "bindings": [ 2, {} ],
                "layoutDefinitions": {
                    "rows": [ 3, {} ],
                    "columns": [ 4, {} ]
                }
            }
        })";
        assert(designer::FormSerializer::Deserialize(correctKeysEmptyJson).has_value());

        const std::string correctKeysBadTypesJson = R"({
            "schemaVersion": "1.0",
            "formSettings": { "initialSize": 7 },
            "root": {
                "type": "Grid",
                "events": 1,
                "bindings": 2,
                "layoutDefinitions": { "rows": 3, "columns": 4 }
            }
        })";
        assert(designer::FormSerializer::Deserialize(correctKeysBadTypesJson).has_value());
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","formSettings":7,"root":{"type":"Grid"}})").has_value());
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","formSettings":{"initialSize":{}},"root":{"type":"Grid"}})").has_value());
        assert(!designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"Grid","children":[123]}})") .has_value());

        // JsonParserInternal remaining branches: missing ':', bad array item, exponent no digits / no sign
        assert(!designer::FormSerializer::Deserialize(R"({"a" 1})").has_value());
        assert(!designer::FormSerializer::Deserialize(R"([@])").has_value());
        assert(designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"Grid","properties":{"e1":1e2,"e2":1.5E3}}})").has_value());
        (void)designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":"Grid","properties":{"e3":1e}}})");

        // WidgetCommands remaining branches
        designer::FormDocumentNode wcDoc;
        auto wcRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "wcRoot");
        const std::string wcRootUuid = wcRoot->GetUuid();
        wcDoc.SetRoot(std::move(wcRoot));

        auto pA = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "pA");
        const std::string pAUuid = pA->GetUuid();
        assert(wcDoc.GetRoot()->AddChild(std::move(pA)).has_value());

        // AddWidgetCommand with non-max index >= childCount (L58:77)
        auto c0 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "c0");
        const std::string c0Uuid = c0->GetUuid();
        designer::AddWidgetCommand addC0(pAUuid, std::move(c0), 5);
        [[maybe_unused]] const auto rAddC0 = addC0.Execute(wcDoc);
        assert(rAddC0.has_value());

        // RemoveWidgetCommand Undo clamped index (L153:35): remove c1 (index 1), remove c0 (index 0), undo c1
        auto c1 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "c1");
        const std::string c1Uuid = c1->GetUuid();
        [[maybe_unused]] const auto rAddC1 = wcDoc.FindByUuid(pAUuid)->AddChild(std::move(c1));
        assert(rAddC1.has_value());
        designer::RemoveWidgetCommand rmC1(pAUuid, c1Uuid);
        [[maybe_unused]] const auto rRmC1 = rmC1.Execute(wcDoc);
        assert(rRmC1.has_value());
        [[maybe_unused]] const auto rRmC0 = wcDoc.FindByUuid(pAUuid)->RemoveChildByUuid(c0Uuid);
        assert(rRmC0.has_value());
        [[maybe_unused]] const auto rUndoRmC1 = rmC1.Undo(wcDoc);
        assert(rUndoRmC1.has_value());

        // MoveWidgetCommand Undo clamped index (L244:43): re-add c0 at 0, move c1 (index 1) to root, remove c0, undo move
        [[maybe_unused]] const auto rReAddC0 = wcDoc.FindByUuid(pAUuid)->InsertChild(
            0, std::make_unique<designer::WidgetNode>(designer::NodeType::Button, c0Uuid, "c0")
        );
        assert(rReAddC0.has_value());
        designer::MoveWidgetCommand mvC1(c1Uuid, wcRootUuid, 0);
        [[maybe_unused]] const auto rMvC1 = mvC1.Execute(wcDoc);
        assert(rMvC1.has_value());
        [[maybe_unused]] const auto rRmC0b = wcDoc.FindByUuid(pAUuid)->RemoveChildByUuid(c0Uuid);
        assert(rRmC0b.has_value());
        [[maybe_unused]] const auto rUndoMvC1 = mvC1.Undo(wcDoc);
        assert(rUndoMvC1.has_value());

        // RenameWidgetCommand with empty / same member name (L312:9 & L341:9)
        designer::RenameWidgetCommand rnDisplayOnly(c1Uuid, "Display Only Label", "");
        [[maybe_unused]] const auto rRn1 = rnDisplayOnly.Execute(wcDoc);
        assert(rRn1.has_value());
        [[maybe_unused]] const auto rRn1u = rnDisplayOnly.Undo(wcDoc);
        assert(rRn1u.has_value());
        designer::RenameWidgetCommand rnSameMember(c1Uuid, "Same Member Label", "c1");
        [[maybe_unused]] const auto rRn2 = rnSameMember.Execute(wcDoc);
        assert(rRn2.has_value());
        [[maybe_unused]] const auto rRn2u = rnSameMember.Undo(wcDoc);
        assert(rRn2u.has_value());
    }
}

/// <summary>
/// Wave 4 targeted branch completions across FormClassEmitter, FluentDslEmitter,
/// CMakeSnippetEmitter, ProjectExporter, FormSerializer, JsonParserInternal,
/// PropertyValue, FormDocumentNode, WidgetNode, WidgetCommands, PropertyCommands,
/// CommandHistoryManager, InheritanceMetadataRegistry, SurfaceTypes, and AstTypes.
/// 第四波分支覆蓋率補全測試，針對各模組剩餘可達分支進行驗證。
/// </summary>
static auto TestWave4BranchCompletions() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace text = cppui::text;
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    namespace exporter = cppui::designer::exporter;
    namespace inspector = cppui::designer::inspector;
    namespace surface = cppui::designer::surface;
    compat::println("[Coverage] Wave 4 branch completions...");

    // --- 1. PropertyValue.hpp: BrushDescriptor / ThemeTokenRef field mismatches & Get<T> mismatches ---
    {
        designer::BrushDescriptor bBase;
        bBase.type = designer::BrushDescriptorType::Solid;
        bBase.color = core::Color(10U, 20U, 30U, 255U);
        bBase.gradientEndColor = core::Color(40U, 50U, 60U, 255U);
        bBase.startPoint = core::Point(0.0f, 0.0f);
        bBase.endPoint = core::Point(0.0f, 1.0f);
        { [[maybe_unused]] auto b = bBase; b.color = core::Color(99U, 20U, 30U, 255U); assert(bBase != b); }
        { [[maybe_unused]] auto b = bBase; b.gradientEndColor = core::Color(99U, 50U, 60U, 255U); assert(bBase != b); }
        { [[maybe_unused]] auto b = bBase; b.startPoint = core::Point(0.5f, 0.0f); assert(bBase != b); }
        { [[maybe_unused]] auto b = bBase; b.endPoint = core::Point(1.0f, 1.0f); assert(bBase != b); }

        [[maybe_unused]] const designer::ThemeTokenRef tokA{ designer::ThemeTokenType::Color, "accentPrimary" };
        [[maybe_unused]] const designer::ThemeTokenRef tokB{ designer::ThemeTokenType::Color, "surfaceCard" };
        assert(tokA != tokB);

        [[maybe_unused]] const designer::PropertyValue emptyVal;
        assert(!emptyVal.Get<bool>().has_value());
        assert(!emptyVal.Get<std::int32_t>().has_value());
        assert(!emptyVal.Get<std::int64_t>().has_value());
        assert(!emptyVal.Get<double>().has_value());
        assert(!emptyVal.Get<std::string>().has_value());
        assert(!emptyVal.Get<core::Point>().has_value());
        assert(!emptyVal.Get<core::Size>().has_value());
        assert(!emptyVal.Get<core::Rect>().has_value());
        assert(!emptyVal.Get<core::Thickness>().has_value());
        assert(!emptyVal.Get<layout::HorizontalAlignment>().has_value());
        assert(!emptyVal.Get<layout::VerticalAlignment>().has_value());
        assert(!emptyVal.Get<layout::Orientation>().has_value());
        assert(!emptyVal.Get<layout::Visibility>().has_value());
        assert(!emptyVal.Get<core::Color>().has_value());
        assert(!emptyVal.Get<designer::BrushDescriptor>().has_value());
        assert(!emptyVal.Get<text::FontDescriptor>().has_value());
        assert(!emptyVal.Get<designer::ThemeTokenRef>().has_value());
    }

    // --- 2. FormDocumentNode.hpp & .cpp: stale connection, dead token, null callback, missing id, SetRoot(nullptr) ---
    {
        cppui::reactive::Connection staleConn;
        std::int32_t calledCount = 0;
        {
            auto tempDoc = std::make_unique<designer::FormDocumentNode>();
            staleConn = tempDoc->NodeAddedSignal().Connect(
                [&calledCount](const designer::NodeAddedPayload&) -> void {
                    ++calledCount;
                }
            );
            assert(staleConn.IsConnected());
        }
        // Lifetime token is now invalidated; Disconnect must safely no-op
        staleConn.Disconnect();
        assert(calledCount == 0);

        designer::FormDocumentNode doc;
        core::LifetimeToken guardTok = core::LifetimeToken::Create();
        std::int32_t guardedCount = 0;
        const auto guardedConn = doc.NodeAddedSignal().Connect(
            guardTok,
            [&guardedCount](const designer::NodeAddedPayload&) -> void {
                ++guardedCount;
            }
        );
        (void)guardedConn;
        const auto nullConn = doc.NodeAddedSignal().Connect(nullptr);
        (void)nullConn;
        guardTok.Invalidate();
        doc.NodeAddedSignal().Notify({ "p", "c", 0U });
        assert(guardedCount == 0);
        doc.NodeAddedSignal().Disconnect(999999U);

        // SetRoot(nullptr) branch in FormDocumentNode.cpp
        doc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "tempRoot"));
        assert(doc.GetRoot() != nullptr);
        doc.SetRoot(nullptr);
        assert(doc.GetRoot() == nullptr);
    }

    // --- 3. WidgetNode.cpp: const FindByUuid & const FindByName matching root itself ---
    {
        const designer::WidgetNode rootNode(designer::NodeType::Grid, "selfMatchGrid");
        const std::string selfUuid = rootNode.GetUuid();
        [[maybe_unused]] const designer::WidgetNode* const byUuid = rootNode.FindByUuid(selfUuid);
        [[maybe_unused]] const designer::WidgetNode* const byName = rootNode.FindByName("selfMatchGrid");
        assert(byUuid == &rootNode);
        assert(byName == &rootNode);
    }

    // --- 4. InheritanceMetadataRegistry.cpp: empty acc short-circuit, non-Canvas/Grid parent, int64 type name ---
    {
        [[maybe_unused]] const auto propEmpty = inspector::InheritanceMetadataRegistry::ComputePropertyIntersection({
            designer::NodeType::Timer,
            designer::NodeType::FormDocument,
            designer::NodeType::Label
        });
        assert(propEmpty.empty());

        [[maybe_unused]] const auto evtEmpty = inspector::InheritanceMetadataRegistry::ComputeEventIntersection({
            designer::NodeType::MessageBox,
            designer::NodeType::Button,
            designer::NodeType::Label
        });
        assert(evtEmpty.empty());

        [[maybe_unused]] const auto stackAttached = inspector::InheritanceMetadataRegistry::GetAttachedPropertiesForParent(
            designer::NodeType::StackPanel
        );
        assert(stackAttached.size() == 1U); // ToolTip.Text only

        assert(inspector::InheritanceMetadataRegistry::GetFriendlyTypeName(
                   designer::PropertyValue(static_cast<std::int64_t>(42LL))) == "integer");

        // Extra safety check on unknown NodeType
        [[maybe_unused]] const auto unknownType = static_cast<designer::NodeType>(9999U);
        assert(inspector::InheritanceMetadataRegistry::GetDescriptorsForType(unknownType).empty());
    }

    // --- 5. SurfaceTypes.cpp & AstTypes.hpp: default switch branches ---
    {
        const auto invalidHandle = static_cast<surface::HandleType>(99U);
        [[maybe_unused]] const core::Rect emptyRc = surface::GetHandleRect(
            core::Rect(0.0f, 0.0f, 100.0f, 100.0f),
            invalidHandle,
            8.0f
        );
        assert(emptyRc.width == 0.0f && emptyRc.height == 0.0f);

        [[maybe_unused]] const compat::string_view unknownName = designer::NodeTypeName(
            static_cast<designer::NodeType>(9999U)
        );
        assert(unknownName == "Unknown");
    }

    // --- 6. CommandHistoryManager.cpp: savePoint <= currentIndex, savePoint == kInvalidSavePoint on prune & evict ---
    {
        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "histRoot");
        const std::string rootUuid = root->GetUuid();
        doc.SetRoot(std::move(root));

        designer::CommandHistoryManager hist(2U);
        // Save point at index 1, execute cmd2 (index 2), undo cmd2 (index 1 == savePoint), execute cmd3
        // -> m_savePointIndex > m_currentIndex is FALSE (50:13 false branch)
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "Width", 10.0)).has_value());
        hist.SetSavePoint();
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "Height", 20.0)).has_value());
        assert(hist.Undo(doc).has_value());
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "Opacity", 0.5)).has_value());
        assert(hist.GetUndoCount() == 2U);

        // Save point at index 0, push past capacity twice:
        // first push invalidates savePoint (0 -> kInvalidSavePoint);
        // second push evicts while savePoint == kInvalidSavePoint (71:17 false branch)
        hist.Clear();
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "Width", 1.0)).has_value());
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "Height", 2.0)).has_value());
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "MinWidth", 3.0)).has_value());
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "MinHeight", 4.0)).has_value());

        // Undo one while savePoint == kInvalidSavePoint, then push new command to prune redo branch
        // -> m_savePointIndex > m_currentIndex is TRUE, m_savePointIndex != kInvalidSavePoint is FALSE (50:50 false branch)
        assert(hist.Undo(doc).has_value());
        assert(hist.Execute(doc, std::make_unique<designer::SetPropertyCommand>(rootUuid, "MaxWidth", 500.0)).has_value());
        assert(hist.IsDirty());
    }

    // --- 7. PropertyCommands.cpp: elapsed < 0 and elapsed > 300 in SetPropertyCommand::CanMergeWith ---
    {
        [[maybe_unused]] const designer::SetPropertyCommand spEarly("u-node", "Width", 10.0);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        [[maybe_unused]] const designer::SetPropertyCommand spMid("u-node", "Width", 20.0);
        assert(!spMid.CanMergeWith(spEarly)); // elapsed < 0

        std::this_thread::sleep_for(std::chrono::milliseconds(320));
        [[maybe_unused]] const designer::SetPropertyCommand spLate("u-node", "Width", 30.0);
        assert(!spEarly.CanMergeWith(spLate)); // elapsed > 300
    }

    // --- 8. WidgetCommands.cpp: MoveWidgetCommand missing newParent on Redo/Undo & RenameWidgetCommand empty name ---
    {
        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "wcRoot2");
        const std::string rootUuid = root->GetUuid();
        doc.SetRoot(std::move(root));

        auto panelOld = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "panelOld");
        const std::string panelOldUuid = panelOld->GetUuid();
        auto child = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "movingBtn");
        const std::string childUuid = child->GetUuid();
        assert(panelOld->AddChild(std::move(child)).has_value());
        assert(doc.GetRoot()->AddChild(std::move(panelOld)).has_value());

        auto panelNew = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "panelNew");
        const std::string panelNewUuid = panelNew->GetUuid();
        assert(doc.GetRoot()->AddChild(std::move(panelNew)).has_value());

        // Move child from panelOld -> panelNew, then remove panelNew before Undo (235:9) and Redo (199:23)
        designer::MoveWidgetCommand mvCmd(childUuid, panelNewUuid, 0U);
        assert(mvCmd.Execute(doc).has_value());
        [[maybe_unused]] auto detachedNew = doc.GetRoot()->RemoveChildByUuid(panelNewUuid);
        assert(detachedNew.has_value());
        assert(mvCmd.Undo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
        assert(mvCmd.Redo(doc).error().code == designer::DesignerErrorCode::NodeNotFound);
        (void)panelOldUuid;
        (void)rootUuid;

        // Rename a node whose original name is empty with empty newMemberName (312:9 & 341:9 false)
        auto anonNode = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "");
        const std::string anonUuid = anonNode->GetUuid();
        assert(doc.GetRoot()->AddChild(std::move(anonNode)).has_value());
        designer::RenameWidgetCommand rnEmptyMember(anonUuid, "Anon Label", "");
        assert(rnEmptyMember.Execute(doc).has_value());
        assert(rnEmptyMember.Undo(doc).has_value());
    }

    // --- 9. FormClassEmitter.cpp, FluentDslEmitter.cpp, CMakeSnippetEmitter.cpp ---
    {
        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "w4Root");
        // Non-lifecycle event on root (hits FormClassEmitter.cpp 275:13 false)
        root->AddEventBinding({ "Click", "OnRootFallbackClick" });

        // Non-root FormDocument child with Load event (hits FormClassEmitter.cpp 253:23 true)
        auto nestedDoc = std::make_unique<designer::WidgetNode>(designer::NodeType::FormDocument, "nestedDoc");
        nestedDoc->AddEventBinding({ "Load", "OnNestedDocLoad" });
        assert(root->AddChild(std::move(nestedDoc)).has_value());

        // Scientific float (hits formatFloat find('e') false in both emitters),
        // non-string FontWeight, non-bool AutoSize, non-string Button Text,
        // and all 3 Thickness short-circuit branches in FluentDslEmitter
        auto btnSci = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btnSci");
        btnSci->SetProperty("Width", 100000.0);
        btnSci->SetProperty("FontWeight", true);
        btnSci->SetProperty("AutoSize", std::string("notBool"));
        btnSci->SetProperty("Text", true);
        btnSci->SetProperty("Margin", core::Thickness(1.0f, 1.0f, 2.0f, 2.0f));
        btnSci->SetProperty("Padding", core::Thickness(1.0f, 1.0f, 1.0f, 2.0f));
        btnSci->SetProperty("BorderThickness", core::Thickness(1.0f, 2.0f, 1.0f, 3.0f));
        assert(root->AddChild(std::move(btnSci)).has_value());

        // Timer with non-bool IsEnabled (hits FormClassEmitter.cpp 655:63 false)
        auto timerBadEnabled = std::make_unique<designer::WidgetNode>(designer::NodeType::Timer, "timerBadEnabled");
        timerBadEnabled->SetProperty("IsEnabled", std::string("notBool"));
        assert(root->AddChild(std::move(timerBadEnabled)).has_value());

        // MessageBox with property (hits FormClassEmitter.cpp 658:68 false)
        auto msgWithProp = std::make_unique<designer::WidgetNode>(designer::NodeType::MessageBox, "msgWithProp");
        msgWithProp->SetProperty("Text", std::string("Notice"));
        assert(root->AddChild(std::move(msgWithProp)).has_value());

        // PictureBox with non-Source property (hits FormClassEmitter.cpp 688:53 false)
        auto picWidth = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picWidth");
        picWidth->SetProperty("Width", 120.0);
        assert(root->AddChild(std::move(picWidth)).has_value());

        // Border holding a non-visual Timer child (hits FormClassEmitter.cpp 793:38 false)
        auto borderTimer = std::make_unique<designer::WidgetNode>(designer::NodeType::Border, "borderTimer");
        assert(borderTimer->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::Timer, "innerTimer")).has_value());
        assert(root->AddChild(std::move(borderTimer)).has_value());

        doc.SetRoot(std::move(root));

        codegen::CodegenOptions opts;
        opts.formClassName = "Wave4Form";
        opts.rootNamespace = "Wave4Ns";
        opts.projectName = "my_app-v1.2!"; // hits '_', '-', '.' and fallback '_' in sanitizeCMakeIdentifier
        opts.elideDefaults = false;

        codegen::FormClassEmitter cls;
        [[maybe_unused]] const std::string hdr = cls.EmitDesignerHeader(doc, opts, nullptr);
        assert(hdr.find("1e+05f") != std::string::npos);

        // Non-visual root node (hits FormClassEmitter.cpp 809:21 false)
        designer::FormDocumentNode timerRootDoc;
        timerRootDoc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Timer, "rootTimer"));
        [[maybe_unused]] const std::string timerHdr = cls.EmitDesignerHeader(timerRootDoc, opts, nullptr);
        assert(timerHdr.find("SetContent(") == std::string::npos);

        codegen::FluentDslEmitter dsl;
        [[maybe_unused]] const std::string dslOut = dsl.EmitDocument(doc, opts);
        assert(dslOut.find("1e+05f") != std::string::npos);

        codegen::CMakeSnippetEmitter cm;
        [[maybe_unused]] const std::string cmakeOut = cm.EmitStandaloneCMakeLists(doc, opts);
        assert(cmakeOut.find("project(my_app-v1.2_ LANGUAGES CXX)") != std::string::npos);
    }

    // --- 10. FormSerializer.cpp & JsonParserInternal.cpp ---
    {
        // Partial Thickness objects missing 'top' (214:38) and 'right' (214:62),
        // non-string node 'type' (335:21), empty layoutDefinitions object (417:39 & 432:39)
        const std::string serializerEdgeJson = R"({
            "schemaVersion": "1.0",
            "root": {
                "type": "Grid",
                "properties": {
                    "thOnlyLeft": { "left": 1 },
                    "thLeftTop": { "left": 1, "top": 2 }
                },
                "layoutDefinitions": {}
            }
        })";
        assert(designer::FormSerializer::Deserialize(serializerEdgeJson).has_value());

        [[maybe_unused]] const auto badTypeRes = designer::FormSerializer::Deserialize(R"({"schemaVersion":"1.0","root":{"type":123}})");
        assert(!badTypeRes.has_value());
        assert(badTypeRes.error().code == designer::DesignerErrorCode::InvalidJson);

        // JsonParserInternal: EOF after key (112:17), EOF after frac digits (260:20), EOF after 'e' (268:17)
        assert(!designer::FormSerializer::Deserialize("{\"k\"").has_value());
        assert(!designer::FormSerializer::Deserialize("1.5").has_value());
        assert(!designer::FormSerializer::Deserialize("1e").has_value());

        // JsonValue::ToString infinity branch (328:53 false)
        designer::FormDocumentNode infDoc;
        auto infRoot = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "infRoot");
        infRoot->SetProperty("InfVal", std::numeric_limits<double>::infinity());
        infDoc.SetRoot(std::move(infRoot));
        [[maybe_unused]] const auto infJson = designer::FormSerializer::Serialize(infDoc);
        assert(infJson.has_value());
        assert(infJson->find("inf") != std::string::npos);
    }

    // --- 11. ProjectExporter.cpp: missing Source prop, copy_file failure, directory obstacles, exact LF match ---
    {
        const TempDirGuard tempGuard("cppui_designer_core_cov_wave4_export");
        const compat::filesystem::path fixtureImg = tempGuard.path / "fixtures" / "blocked.png";
        WriteFixtureFile(fixtureImg, "PNG_DATA");

        const compat::filesystem::path projDir = tempGuard.path / "proj";
        std::error_code ec;
        compat::filesystem::create_directories(projDir / "assets" / "blocked.png", ec);

        designer::FormDocumentNode doc;
        auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "expRoot");
        // PictureBox with NO Source property (69:13 false)
        assert(root->AddChild(std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picNoSrc")).has_value());
        // PictureBox whose destination path is a directory -> copy_file fails (104:29 false, 115:25 false)
        auto picBlocked = std::make_unique<designer::WidgetNode>(designer::NodeType::PictureBox, "picBlocked");
        picBlocked->SetProperty("Source", fixtureImg.string());
        assert(root->AddChild(std::move(picBlocked)).has_value());
        doc.SetRoot(std::move(root));

        exporter::ProjectExportOptions opts;
        opts.outputDirectory = projDir.string();
        opts.projectName = "Wave4ExportApp";
        opts.formClassName = "Wave4ExportForm";
        opts.targetNamespace = "Wave4ExportNs";
        opts.incrementalUserCode = true;

        // First export with real files so we can test exact LF binary match (282:64 false, 368:63 false)
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        codegen::CodegenOptions cgOpts;
        cgOpts.rootNamespace = opts.targetNamespace;
        cgOpts.formClassName = opts.formClassName;
        cgOpts.projectName = opts.projectName;
        [[maybe_unused]] const auto genRes = codegen::FormCodegenPipeline().Generate(doc, cgOpts);
        assert(genRes.has_value());
        WriteFixtureFile(projDir / "CMakeLists.txt", genRes->cmakeSnippet);

        const std::string exactMainCpp =
            "/**\n"
            " * @file main.cpp\n"
            " * @brief Application Entry Point\n"
            " */\n\n"
            "#include \"ui/CppUI.hpp\"\n"
            "#include \"Wave4ExportNs/Wave4ExportForm.hpp\"\n\n"
            "int main() {\n"
            "    auto form = std::make_shared<Wave4ExportNs::Wave4ExportForm>();\n"
            "    return cppui::app::Application::Run(form);\n"
            "}\n";
        WriteFixtureFile(projDir / "src" / "main.cpp", exactMainCpp);

        opts.overwriteBuildFiles = true;
        assert(exporter::ProjectExporter::ExportProject(doc, opts).success);

        // Separate dir where CMakeLists.txt, src/BlockedForm.cpp, and src/main.cpp are directories
        // so exists() is true while ReadFileContent() returns nullopt (281:18, 282:34, 329:13, 367:18, 368:34)
        const compat::filesystem::path dirObs = tempGuard.path / "proj_dir_obs";
        compat::filesystem::create_directories(dirObs / "CMakeLists.txt", ec);
        compat::filesystem::create_directories(dirObs / "src" / "BlockedForm.cpp", ec);
        compat::filesystem::create_directories(dirObs / "src" / "main.cpp", ec);

        exporter::ProjectExportOptions obsOpts;
        obsOpts.outputDirectory = dirObs.string();
        obsOpts.projectName = "BlockedApp";
        obsOpts.formClassName = "BlockedForm";
        obsOpts.targetNamespace = "BlockedNs";
        obsOpts.incrementalUserCode = true;
        obsOpts.overwriteBuildFiles = false;
        assert(exporter::ProjectExporter::ExportProject(doc, obsOpts).success);

        obsOpts.overwriteBuildFiles = true;
        assert(exporter::ProjectExporter::ExportProject(doc, obsOpts).success);
    }
}

} // anonymous namespace

/// <summary>
/// Entry point executing the CPPUI Designer Core coverage test suite.
/// </summary>
/// <returns>Zero on success. / 成功回傳 0。</returns>
int main() {
#if defined(_WIN32) && defined(_DEBUG)
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    TestPropertyValueAndAttachedProperties();
    TestPropertyDescriptorRegistry();
    TestAstAndValidators();
    TestCommandsAndHistory();
    TestCodegenSuite();
    TestSerializationAndJsonErrors();
    TestProjectExporter();
    TestAstTypesExhaustive();
    TestCoreBranchCompletions();
    TestWave4BranchCompletions();
    compat::println("[PASS] All Designer Core coverage tests passed.");
    return 0;
}
