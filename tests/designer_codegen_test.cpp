// filepath: tests/designer_codegen_test.cpp
/**
 * @file designer_codegen_test.cpp
 * @brief Unit tests for CPPUI Designer Phase 2 Codegen Engine covering identifier formatting,
 *        Fluent DSL emission, Form partial class trio generation, SourceMap lookups, and AutoSize codegen.
 *        CPPUI Designer 階段 2 程式碼生成引擎 (Codegen Engine) 完整單元測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

/// <summary>
/// Verifies identifier formatting styles and widget type/factory mappings.
/// 驗證識別字命名風格轉換與控制項型別/DSL 工廠對應。
/// </summary>
static auto TestNamingAndStyles() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 1] Identifier Formatting & Naming Styles...");

    assert(codegen::FormatIdentifier("submit_button", codegen::NamingStyle::CamelCase) == "submitButton");
    assert(codegen::FormatIdentifier("submit_button", codegen::NamingStyle::PascalCase) == "SubmitButton");
    assert(codegen::FormatIdentifier("submit_button", codegen::NamingStyle::SnakeCase) == "submit_button");
    assert(codegen::FormatIdentifier("submit_button", codegen::NamingStyle::MemberMStyle) == "m_submitButton");

    assert(codegen::FormatIdentifier("btn-click-me", codegen::NamingStyle::CamelCase) == "btnClickMe");
    assert(codegen::FormatIdentifier("m_txtName", codegen::NamingStyle::CamelCase) == "txtName");
    assert(codegen::FormatIdentifier("m_txtName", codegen::NamingStyle::MemberMStyle) == "m_txtName");

    assert(codegen::GetWidgetCppType(designer::NodeType::Button) == "cppui::controls::Button");
    assert(codegen::GetWidgetCppType(designer::NodeType::Grid) == "cppui::layout::Grid");
    assert(codegen::GetWidgetDslFactory(designer::NodeType::Button) == "Button");

    compat::println("  [PASS] Naming styles and widget type mappings verified.");
}

/// <summary>
/// Verifies Fluent DSL code generation, child nesting, and Grid attached properties.
/// 驗證 Fluent DSL 程式碼生成、預設值剔除、子節點巢狀與 Grid 附加屬性。
/// </summary>
static auto TestFluentDslGeneration() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 2] Fluent DSL Generation & Default Elision...");

    codegen::FluentDslEmitter emitter;
    codegen::CodegenOptions opts;
    opts.elideDefaults = true;

    // 1. Single Button
    // 1. 單一 Button
    const auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myButton");
    btn->SetProperty("Text", std::string("Click Me"));
    btn->SetProperty("Width", 150.0);
    btn->SetProperty("Height", 40.0);
    btn->SetProperty("Background", core::Color(255, 0, 0, 255));

    [[maybe_unused]] const std::string dslBtn = emitter.EmitNode(*btn, opts, 0);
    assert(dslBtn.find("Button(\"Click Me\")") != std::string::npos);
    assert(dslBtn.find(".Width(150.0f)") != std::string::npos);
    assert(dslBtn.find(".Height(40.0f)") != std::string::npos);
    assert(dslBtn.find(".Background(cppui::core::Color(255, 0, 0, 255))") != std::string::npos);

    // 2. Nested StackPanel (VStack containing Button and Label)
    // 2. 巢狀 StackPanel (VStack 持有 Button 與 Label)
    const auto vstack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "mainStack");
    vstack->SetProperty("Orientation", layout::Orientation::Vertical);
    vstack->SetProperty("Spacing", 10.0);

    auto lbl = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "titleLabel");
    lbl->SetProperty("Text", std::string("Welcome"));

    auto btn2 = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "okBtn");
    btn2->SetProperty("Text", std::string("OK"));

    [[maybe_unused]] const auto addLblRes = vstack->AddChild(std::move(lbl));
    assert(addLblRes.has_value());
    [[maybe_unused]] const auto addBtnRes = vstack->AddChild(std::move(btn2));
    assert(addBtnRes.has_value());

    [[maybe_unused]] const std::string dslStack = emitter.EmitNode(*vstack, opts, 0);
    assert(dslStack.find("VStack({") != std::string::npos);
    assert(dslStack.find("Label(\"Welcome\")") != std::string::npos);
    assert(dslStack.find("Button(\"OK\")") != std::string::npos);
    assert(dslStack.find(".Spacing(10.0f)") != std::string::npos);

    // 3. Grid attached properties
    // 3. Grid 附加屬性
    const auto grid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "mainGrid");
    auto gridChild = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "cellBtn");
    gridChild->SetProperty("Text", std::string("In Grid"));
    gridChild->SetAttachedProperty("Grid.Row", std::int32_t(1));
    gridChild->SetAttachedProperty("Grid.Column", std::int32_t(2));
    gridChild->SetAttachedProperty("Grid.RowSpan", std::int32_t(2));
    gridChild->SetAttachedProperty("Grid.ColumnSpan", std::int32_t(3));

    [[maybe_unused]] const auto addGridChildRes = grid->AddChild(std::move(gridChild));
    assert(addGridChildRes.has_value());

    [[maybe_unused]] const std::string dslGrid = emitter.EmitNode(*grid, opts, 0);
    assert(dslGrid.find("Grid({") != std::string::npos);
    assert(dslGrid.find(".Row(1)") != std::string::npos);
    assert(dslGrid.find(".Column(2)") != std::string::npos);
    assert(dslGrid.find(".RowSpan(2)") != std::string::npos);
    assert(dslGrid.find(".ColumnSpan(3)") != std::string::npos);

    compat::println("  [PASS] Fluent DSL emitted with correct chaining and attached properties.");
}

/// <summary>
/// Verifies Form partial class trio generation (designer.hpp, UserHeader, UserSource) and CMake snippet.
/// 驗證 Form Partial Class (Code-Behind) 三檔與 CMake 片段生成。
/// </summary>
static auto TestFormPartialClassGeneration() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 3] Form Partial Class (Code-Behind) Trio Generation...");

    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.className = "UserRegistrationForm";
    settings.targetNamespace = "test_app";
    settings.title = "User Registration";
    settings.initialSize = core::Size(800.0f, 600.0f);
    doc.SetSettings(settings);

    // Root Grid container
    // 根容器 Grid
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "layoutRoot");
    std::vector<layout::RowDefinition> rows;
    rows.emplace_back(layout::GridLength::Pixel(50.0f));
    rows.emplace_back(layout::GridLength::Star(1.0f));
    rootGrid->SetRowDefinitions(rows);

    // Child 1: Named TextBox with TextChanged event
    // 子元件 1: TextBox (具名且有 TextChanged 事件)
    auto txtUser = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "txtUsername");
    txtUser->SetProperty("Placeholder", std::string("Enter your name"));
    txtUser->SetProperty("Width", 200.0);
    txtUser->SetAttachedProperty("Grid.Row", std::int32_t(0));
    txtUser->SetAttachedProperty("Grid.Column", std::int32_t(0));
    txtUser->AddEventBinding(designer::EventBindingDescriptor{ "TextChanged", "OnUsernameChanged" });

    // Child 2: Named Button with Click event
    // 子元件 2: Button (具名且有 Click 事件)
    auto btnSubmit = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btnRegister");
    btnSubmit->SetProperty("Text", std::string("Register Now"));
    btnSubmit->SetProperty("Width", 120.0);
    btnSubmit->SetAttachedProperty("Grid.Row", std::int32_t(1));
    btnSubmit->SetAttachedProperty("Grid.Column", std::int32_t(0));
    btnSubmit->AddEventBinding(designer::EventBindingDescriptor{ "Click", "OnRegisterClicked" });

    [[maybe_unused]] const auto r1 = rootGrid->AddChild(std::move(txtUser));
    assert(r1.has_value());
    [[maybe_unused]] const auto r2 = rootGrid->AddChild(std::move(btnSubmit));
    assert(r2.has_value());

    doc.SetRoot(std::move(rootGrid));

    // Run FormCodegenPipeline
    // 使用 FormCodegenPipeline 執行生成
    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions opts;
    opts.formClassName = "UserRegistrationForm";
    opts.rootNamespace = "test_app";

    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());

    [[maybe_unused]] const auto& res = genRes.value();

    // Verify designer.hpp
    // 檢驗 designer.hpp
    assert(res.designerHeader.find("class UserRegistrationForm_Designer : public cppui::app::Form") != std::string::npos);
    assert(res.designerHeader.find("std::shared_ptr<cppui::controls::TextBox> m_txtUsername;") != std::string::npos);
    assert(res.designerHeader.find("std::shared_ptr<cppui::controls::Button> m_btnRegister;") != std::string::npos);
    assert(res.designerHeader.find("void InitializeComponent();") != std::string::npos);
    assert(res.designerHeader.find("virtual void OnUsernameChanged(compat::string_view text)") != std::string::npos);
    assert(res.designerHeader.find("virtual void OnRegisterClicked(cppui::controls::Button& sender)") != std::string::npos);
    assert(res.designerHeader.find("SetTitle(\"User Registration\");") != std::string::npos);
    assert(res.designerHeader.find("SetFormSize(800, 600);") != std::string::npos);
    assert(res.designerHeader.find("m_txtUsername->OnTextChanged") != std::string::npos);
    assert(res.designerHeader.find("m_btnRegister->OnClick([this](cppui::controls::Button& sender)") != std::string::npos);
    assert(res.designerHeader.find("SetContent(m_layoutRoot);") != std::string::npos);

    // Verify UserHeader (UserRegistrationForm.hpp)
    // 檢驗 UserHeader (UserRegistrationForm.hpp)
    assert(res.userHeader.find("class UserRegistrationForm : public UserRegistrationForm_Designer") != std::string::npos);
    assert(res.userHeader.find("void OnUsernameChanged(compat::string_view text) override;") != std::string::npos);
    assert(res.userHeader.find("void OnRegisterClicked(cppui::controls::Button& sender) override;") != std::string::npos);

    // Verify UserSource (UserRegistrationForm.cpp)
    // 檢驗 UserSource (UserRegistrationForm.cpp)
    assert(res.userSource.find("#include \"test_app/UserRegistrationForm.hpp\"") != std::string::npos);
    assert(res.userSource.find("UserRegistrationForm::UserRegistrationForm() {") != std::string::npos);
    assert(res.userSource.find("InitializeComponent();") != std::string::npos);
    assert(res.userSource.find("void UserRegistrationForm::OnRegisterClicked") != std::string::npos);
    assert(res.userSource.find("void UserRegistrationForm::OnUsernameChanged") != std::string::npos);

    // Verify Standalone CMakeLists.txt
    // 檢驗獨立完整 CMakeLists.txt
    assert(res.cmakeSnippet.find("cmake_minimum_required(VERSION 3.23)") != std::string::npos);
    assert(res.cmakeSnippet.find("project(UserRegistrationFormApp LANGUAGES CXX)") != std::string::npos);
    assert(res.cmakeSnippet.find("set(CMAKE_CXX_STANDARD 23)") != std::string::npos);
    assert(res.cmakeSnippet.find("FetchContent_Declare(") != std::string::npos);
    assert(res.cmakeSnippet.find("FetchContent_MakeAvailable(cppui)") != std::string::npos);
    assert(res.cmakeSnippet.find("include/test_app/UserRegistrationForm.hpp") != std::string::npos);
    assert(res.cmakeSnippet.find("include/test_app/UserRegistrationForm.designer.hpp") != std::string::npos);
    assert(res.cmakeSnippet.find("src/UserRegistrationForm.cpp") != std::string::npos);
    assert(res.cmakeSnippet.find("src/main.cpp") != std::string::npos);
    assert(res.cmakeSnippet.find("target_link_libraries(UserRegistrationFormApp PRIVATE CppUI::CppUI)") != std::string::npos);

    compat::println("  [PASS] Form partial class trio and CMake snippet verified.");
}

/// <summary>
/// Verifies bidirectional SourceMap lookup by UUID, variable name, and line number.
/// 驗證 SourceMap 依 UUID、變數名稱與行號之雙向反查。
/// </summary>
static auto TestSourceMapLookup() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 4] SourceMap Bidirectional Lookup...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "myRoot");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myTestBtn");
    const std::string btnUuid = btn->GetUuid();

    [[maybe_unused]] const auto addRes = root->AddChild(std::move(btn));
    assert(addRes.has_value());
    doc.SetRoot(std::move(root));

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions opts;
    opts.formClassName = "MyWindow";

    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());

    const auto& sm = genRes.value().sourceMap;

    // 1. Lookup symbol by node UUID
    // 1. 依 UUID 反查符號
    const auto symByUuid = sm.FindByNodeUuid(btnUuid);
    assert(symByUuid.has_value());
    assert(symByUuid->memberName == "m_myTestBtn");
    assert(symByUuid->typeName == "cppui::controls::Button");
    assert(symByUuid->spanInDesignerHpp.startLine > 0);

    // 2. Lookup symbol by variable name
    // 2. 依變數名稱反查符號
    [[maybe_unused]] const auto symByName = sm.FindByVariableName("m_myTestBtn");
    assert(symByName.has_value());
    assert(symByName->nodeUuid == btnUuid);

    // 3. Lookup symbol by line number
    // 3. 依行號反查符號
    const std::size_t declLine = symByUuid->spanInDesignerHpp.startLine;
    [[maybe_unused]] const auto symByLine = sm.FindByLine(declLine);
    assert(symByLine.has_value());
    assert(symByLine->nodeUuid == btnUuid);

    compat::println("  [PASS] SourceMap UUID, variable name, and line lookups verified.");
}

/// <summary>
/// Verifies graceful error handling when generating code from an empty or malformed AST.
/// 驗證無效 AST（缺少根節點）之優雅錯誤處理。
/// </summary>
static auto TestErrorHandlingAndEmptyDocs() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 5] Error Handling on Malformed AST...");

    const designer::FormDocumentNode emptyDoc; // No root node / 無根節點
    codegen::FormCodegenPipeline pipeline;

    [[maybe_unused]] const auto res = pipeline.Generate(emptyDoc);
    assert(!res.has_value());
    assert(res.error().code == designer::DesignerErrorCode::InvalidNode);

    compat::println("  [PASS] Error handled gracefully for invalid AST.");
}

/// <summary>
/// Verifies AutoSize and AutoSizeMode code emission in both Fluent DSL and Form partial class emitters.
/// 驗證 AutoSize 與 AutoSizeMode 於 Fluent DSL 與 Form Partial Class 發射器中的程式碼生成。
/// </summary>
static auto TestAutoSizeCodegen() -> void {
    namespace core = cppui::core;
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 6] AutoSize & AutoSizeMode Codegen Integration...");

    // 1. Fluent DSL test (AutoSize = true and AutoSize = false)
    // 1. Fluent DSL 測試 (包含 AutoSize = true 與 AutoSize = false)
    codegen::FluentDslEmitter dslEmitter;
    codegen::CodegenOptions opts;
    opts.elideDefaults = true;

    const auto btnAuto = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "autoBtn");
    btnAuto->SetProperty("Text", std::string("Auto"));
    btnAuto->SetProperty("AutoSize", true);

    [[maybe_unused]] const std::string dslAuto = dslEmitter.EmitNode(*btnAuto, opts, 0);
    assert(dslAuto.find(".AutoSize(true)") != std::string::npos);

    const auto btnFixed = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "fixedBtn");
    btnFixed->SetProperty("Text", std::string("Fixed"));
    btnFixed->SetProperty("AutoSize", false);

    [[maybe_unused]] const std::string dslFixed = dslEmitter.EmitNode(*btnFixed, opts, 0);
    assert(dslFixed.find(".AutoSize") == std::string::npos);

    // 2. Form Partial Class test (Form level and Control level)
    // 2. Form Partial Class 測試 (Form 層級與 Control 層級)
    designer::FormDocumentNode doc;
    designer::FormSettings settings;
    settings.className = "AutoSizeTestForm";
    settings.targetNamespace = "test_app";
    settings.title = "AutoSize Demo";
    settings.initialSize = core::Size(400.0f, 300.0f);
    settings.autoSize = true;
    settings.autoSizeMode = "GrowOnly";
    doc.SetSettings(settings);

    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto label = std::make_unique<designer::WidgetNode>(designer::NodeType::Label, "statusLabel");
    label->SetProperty("Text", std::string("Ready"));
    label->SetProperty("AutoSize", true);

    [[maybe_unused]] const auto addRes = rootCanvas->AddChild(std::move(label));
    assert(addRes.has_value());
    doc.SetRoot(std::move(rootCanvas));

    codegen::FormCodegenPipeline pipeline;
    opts.formClassName = "AutoSizeTestForm";
    opts.rootNamespace = "test_app";

    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());

    [[maybe_unused]] const auto& res = genRes.value();
    // Verify Form AutoSize initialization
    // 驗證 Form AutoSize 初始化
    assert(res.designerHeader.find("SetAutoSize(true);") != std::string::npos);
    assert(res.designerHeader.find("SetAutoSizeMode(cppui::app::AutoSizeMode::GrowOnly);") != std::string::npos);
    // Verify control AutoSize emission
    // 驗證控制項 AutoSize 生成
    assert(res.designerHeader.find("m_statusLabel->SetAutoSize(true);") != std::string::npos);

    compat::println("  [PASS] AutoSize and AutoSizeMode Fluent DSL & Form class codegen verified.");
}

/// <summary>
/// Verifies standalone CMakeLists generation with custom projectName and empty rootNamespace.
/// 驗證自訂 projectName 與空 rootNamespace 下的獨立 CMakeLists 生成。
/// </summary>
static auto TestStandaloneCMakeProjectOptions() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 7] Standalone CMake Project Options & Namespace Edge Cases...");

    designer::FormDocumentNode doc;
    doc.SetRoot(std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "canvasRoot"));

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions opts;
    opts.formClassName = "OrderForm";
    opts.projectName = "My Cool System";
    opts.rootNamespace = "";

    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());

    [[maybe_unused]] const auto& res = genRes.value();
    assert(res.userSource.find("#include \"OrderForm.hpp\"") != std::string::npos);
    assert(res.cmakeSnippet.find("project(My_Cool_System LANGUAGES CXX)") != std::string::npos);
    assert(res.cmakeSnippet.find("add_executable(My_Cool_System") != std::string::npos);
    assert(res.cmakeSnippet.find("include/OrderForm.hpp") != std::string::npos);
    assert(res.cmakeSnippet.find("include/OrderForm.designer.hpp") != std::string::npos);
    assert(res.cmakeSnippet.find("CMAKE_MSVC_RUNTIME_LIBRARY") != std::string::npos);

    compat::println("  [PASS] Custom projectName sanitization and flat include layout verified.");
}

/// <summary>
/// Verifies FontWeight double/int/string codegen, initialization comments, and full event parameters.
/// 驗證 FontWeight 浮點與整數型別修復、元件初始化上方名稱註解及所有事件完整參數生成。
/// </summary>
static auto TestFontWeightCommentsAndEventParams() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 8] FontWeight Type Safety, Init Comments & Event Parameters...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "mainCanvas");
    root->AddEventBinding({ "Closing", "OnMainFormClosing" });

    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btnLogin");
    btn->SetProperty("DisplayName", designer::PropertyValue(std::string("登入按鈕")));
    btn->SetProperty("Content", designer::PropertyValue(std::string("登入")));
    btn->SetProperty("FontWeight", designer::PropertyValue(400.0)); // double from JSON deserialization / 模擬 JSON 反序列化之 double
    btn->AddEventBinding({ "Click", "OnBtnLoginClick" });
    btn->AddEventBinding({ "PointerPressed", "OnBtnLoginPointerPressed" });
    btn->AddEventBinding({ "KeyDown", "OnBtnLoginKeyDown" });
    btn->AddEventBinding({ "GotFocus", "OnBtnLoginGotFocus" });

    auto combo = std::make_unique<designer::WidgetNode>(designer::NodeType::ComboBox, "roleCombo");
    combo->SetProperty("FontWeight", designer::PropertyValue(std::string("SemiBold")));
    combo->AddEventBinding({ "SelectionChanged", "OnRoleComboSelectionChanged" });

    assert(root->AddChild(std::move(btn)).has_value());
    assert(root->AddChild(std::move(combo)).has_value());
    doc.SetRoot(std::move(root));

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions opts;
    opts.formClassName = "LoginForm";
    opts.rootNamespace = "App";
    opts.elideDefaults = false;

    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());
    [[maybe_unused]] const auto& res = genRes.value();

    // 1. FontWeight must never emit 400.0f
    // 1. 確保不出現錯誤的 400.0f
    assert(res.designerHeader.find("SetFontWeight(400.0f)") == std::string::npos);
    assert(res.designerHeader.find("m_btnLogin->SetFontWeight(cppui::text::FontWeight::Normal);") != std::string::npos);
    assert(res.designerHeader.find("m_roleCombo->SetFontWeight(cppui::text::FontWeight::SemiBold);") != std::string::npos);

    // 2. Initialization comment header above widget configuration
    // 2. 元件初始化區塊上方之名稱註解
    assert(res.designerHeader.find("//\n    // 登入按鈕 (m_btnLogin)\n    //\n") != std::string::npos);

    // 3. Full event parameters in virtual stubs, InitializeComponent lambdas, and user code
    // 3. 虛擬常式、繫結 Lambda 與 Code-Behind 皆包含完整事件參數
    assert(res.designerHeader.find("virtual void OnBtnLoginClick(cppui::controls::Button& sender)") != std::string::npos);
    assert(res.designerHeader.find("m_btnLogin->OnPointerPressed([this](cppui::input::PointerEventArgs& e)") != std::string::npos);
    assert(res.designerHeader.find("m_btnLogin->OnKeyDown([this](cppui::input::KeyEventArgs& e)") != std::string::npos);
    assert(res.designerHeader.find("m_btnLogin->OnGotFocus([this](cppui::input::FocusEventArgs& e)") != std::string::npos);
    assert(res.designerHeader.find("m_roleCombo->AddSelectionChangedHandler([this](cppui::controls::ComboBox& sender, std::int32_t selectedIndex)") != std::string::npos);
    assert(res.designerHeader.find("this->OnClosing([this](cppui::app::Form& sender, cppui::app::FormClosingEventArgs& e)") != std::string::npos);
    assert(res.userHeader.find("void OnBtnLoginPointerPressed(cppui::input::PointerEventArgs& e) override;") != std::string::npos);
    assert(res.userSource.find("void LoginForm::OnBtnLoginClick(cppui::controls::Button& sender)") != std::string::npos);

    compat::println("  [PASS] FontWeight, init comments, and full event parameter codegen verified.");
}

/// <summary>
/// Verifies SerialPort and BluetoothPort non-visual code emission in FormClassEmitter.
/// 驗證 SerialPort 與 BluetoothPort 非視覺元件於 FormClassEmitter 之標頭、屬性與事件生成。
/// </summary>
static auto TestSerialAndBluetoothCodegen() -> void {
    namespace designer = cppui::designer;
    namespace codegen = cppui::designer::codegen;
    compat::println("[Test 9] SerialPort & BluetoothPort Codegen...");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "mainCanvas");

    auto serial = std::make_unique<designer::WidgetNode>(designer::NodeType::SerialPort, "serial1");
    serial->SetProperty("PortName", designer::PropertyValue(std::string("COM3")));
    serial->SetProperty("BaudRate", designer::PropertyValue(std::int32_t(9600)));
    serial->SetProperty("DataBits", designer::PropertyValue(std::int32_t(7)));
    serial->SetProperty("Parity", designer::PropertyValue(std::string("Odd")));
    serial->SetProperty("StopBits", designer::PropertyValue(std::string("Two")));
    serial->SetProperty("FlowControl", designer::PropertyValue(std::string("HardwareRtsCts")));
    serial->SetProperty("ReadTimeoutMs", designer::PropertyValue(std::int32_t(250)));
    serial->SetProperty("NewLine", designer::PropertyValue(std::string("\n")));
    serial->SetProperty("DtrEnable", designer::PropertyValue(true));
    serial->SetProperty("RtsEnable", designer::PropertyValue(false));
    serial->AddEventBinding({ "DataReceived", "OnSerial1DataReceived" });
    serial->AddEventBinding({ "ErrorReceived", "OnSerial1ErrorReceived" });
    serial->AddEventBinding({ "ConnectionChanged", "OnSerial1ConnectionChanged" });

    auto bt = std::make_unique<designer::WidgetNode>(designer::NodeType::BluetoothPort, "bt1");
    bt->SetProperty("DeviceAddress", designer::PropertyValue(std::string("AA:BB:CC:DD:EE:01")));
    bt->SetProperty("DeviceName", designer::PropertyValue(std::string("TestPeer")));
    bt->SetProperty("Channel", designer::PropertyValue(std::int32_t(5)));
    bt->SetProperty("Role", designer::PropertyValue(std::string("Server")));
    bt->SetProperty("ReadTimeoutMs", designer::PropertyValue(std::int32_t(500)));
    bt->SetProperty("NewLine", designer::PropertyValue(std::string("\r\n")));
    bt->AddEventBinding({ "DataReceived", "OnBt1DataReceived" });

    assert(root->AddChild(std::move(serial)).has_value());
    assert(root->AddChild(std::move(bt)).has_value());
    doc.SetRoot(std::move(root));

    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions opts;
    opts.formClassName = "CommForm";
    opts.rootNamespace = "CommApp";
    const auto genRes = pipeline.Generate(doc, opts);
    assert(genRes.has_value());
    [[maybe_unused]] const auto& res = genRes.value();

    assert(res.designerHeader.find("#include <vector>") != std::string::npos);
    assert(res.designerHeader.find("#include \"ui/io/SerialPort.hpp\"") != std::string::npos);
    assert(res.designerHeader.find("#include \"ui/io/BluetoothPort.hpp\"") != std::string::npos);
    assert(res.designerHeader.find("std::shared_ptr<cppui::io::SerialPort> m_serial1;") != std::string::npos);
    assert(res.designerHeader.find("std::shared_ptr<cppui::io::BluetoothPort> m_bt1;") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetPortName(\"COM3\");") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetBaudRate(9600U);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetDataBits(static_cast<std::uint8_t>(7));") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetParity(cppui::io::SerialParity::Odd);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetStopBits(cppui::io::SerialStopBits::Two);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetFlowControl(cppui::io::SerialFlowControl::HardwareRtsCts);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetReadTimeoutMs(250U);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetNewLine(\"\\n\");") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetDtrEnable(true);") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->SetRtsEnable(false);") != std::string::npos);
    assert(res.designerHeader.find("m_bt1->SetDeviceAddress(\"AA:BB:CC:DD:EE:01\");") != std::string::npos);
    assert(res.designerHeader.find("m_bt1->SetDeviceName(\"TestPeer\");") != std::string::npos);
    assert(res.designerHeader.find("m_bt1->SetChannel(static_cast<std::uint8_t>(5));") != std::string::npos);
    assert(res.designerHeader.find("m_bt1->SetRole(cppui::io::BluetoothRole::Server);") != std::string::npos);
    assert(res.designerHeader.find("m_bt1->SetNewLine(\"\\r\\n\");") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->OnDataReceived([this](const std::vector<std::uint8_t>& data)") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->OnErrorReceived([this](const cppui::io::IoError& error)") != std::string::npos);
    assert(res.designerHeader.find("m_serial1->OnConnectionChanged([this](bool connected)") != std::string::npos);
    assert(res.designerHeader.find("AddChild(m_serial1)") == std::string::npos);
    assert(res.designerHeader.find("AddChild(m_bt1)") == std::string::npos);

    compat::println("  [PASS] SerialPort & BluetoothPort codegen verified.");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("=================================================");
    compat::println(" [CPPUI Designer Phase 2] Codegen Engine Unit Tests");
    compat::println("=================================================");

    TestNamingAndStyles();
    TestFluentDslGeneration();
    TestFormPartialClassGeneration();
    TestSourceMapLookup();
    TestErrorHandlingAndEmptyDocs();
    TestAutoSizeCodegen();
    TestStandaloneCMakeProjectOptions();
    TestFontWeightCommentsAndEventParams();
    TestSerialAndBluetoothCodegen();

    compat::println("=================================================");
    compat::println(" All 9 Designer Codegen Engine Test Suites Passed!");
    compat::println("=================================================");

    return 0;
}
