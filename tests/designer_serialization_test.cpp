// filepath: tests/designer_serialization_test.cpp
/**
 * @file designer_serialization_test.cpp
 * @brief Unit tests for lossless .cppui.json serialization round-trip,
 *        default value elision, and malformed JSON fault tolerance.
 *        .cppui.json 無損序列化 (Round-Trip)、預設值剔除與損毀輸入容錯單元測試。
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
/// Verifies deterministic lossless AST -> JSON -> AST -> JSON round-trip serialization.
/// 驗證 AST -> JSON -> AST -> JSON 確定性無損往返序列化。
/// </summary>
static auto TestRoundTripLossless() -> void {
    namespace core = cppui::core;
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    compat::println("--- Running TestRoundTripLossless ---");

    designer::FormSettings s;
    s.className = "ComplexForm";
    s.targetNamespace = "EnterpriseApp";
    s.title = "企業級表單測試";
    s.initialSize = core::Size(1024.0f, 768.0f);
    s.defaultTheme = "Dark";
    s.useMvvm = true;
    s.useIoC = true;

    designer::FormDocumentNode doc1(s);

    // Root Grid
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");
    rootGrid->SetRowDefinitions({
        layout::RowDefinition(layout::GridLength::Auto()),
        layout::RowDefinition(layout::GridLength::Star(1.0f)),
        layout::RowDefinition(layout::GridLength::Pixel(50.0f))
    });
    rootGrid->SetColumnDefinitions({
        layout::ColumnDefinition(layout::GridLength::Auto()),
        layout::ColumnDefinition(layout::GridLength::Star(1.0f))
    });

    // 1. StackPanel
    auto stack = std::make_unique<designer::WidgetNode>(designer::NodeType::StackPanel, "navStack");
    stack->SetProperty("Orientation", designer::PropertyValue(layout::Orientation::Horizontal));
    stack->SetProperty("Spacing", designer::PropertyValue(8.0));
    stack->SetAttachedProperty(designer::AttachedProperties::GridRow, designer::PropertyValue(static_cast<std::int32_t>(0)));
    stack->SetAttachedProperty(designer::AttachedProperties::GridColumn, designer::PropertyValue(static_cast<std::int32_t>(0)));

    // 2. Button
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "submitBtn");
    btn->SetProperty("Content", designer::PropertyValue(std::string("送出表單")));
    btn->SetProperty("Width", designer::PropertyValue(120.0));
    btn->SetProperty("Height", designer::PropertyValue(36.0));
    btn->AddEventBinding({ "Click", "OnSubmitClicked" });
    btn->AddDataBinding({ "Content", "ViewModel.SubmitLabel", designer::BindingMode::OneWay });

    // 3. TextBox
    auto tb = std::make_unique<designer::WidgetNode>(designer::NodeType::TextBox, "inputAccount");
    tb->SetProperty("Placeholder", designer::PropertyValue(std::string("請輸入帳號...")));
    tb->SetProperty("Width", designer::PropertyValue(200.0));
    tb->AddDataBinding({ "Text", "ViewModel.AccountName", designer::BindingMode::TwoWay });

    assert(stack->AddChild(std::move(btn)).has_value());
    assert(stack->AddChild(std::move(tb)).has_value());
    assert(rootGrid->AddChild(std::move(stack)).has_value());
    doc1.SetRoot(std::move(rootGrid));

    // First serialization: AST1 -> JSON1
    // 第一次序列化: AST1 -> JSON1
    const auto ser1 = designer::FormSerializer::Serialize(doc1);
    assert(ser1.has_value());
    const std::string& json1 = ser1.value();
    assert(!json1.empty());

    // Deserialization: JSON1 -> AST2
    // 反序列化: JSON1 -> AST2
    auto deser1 = designer::FormSerializer::Deserialize(json1);
    assert(deser1.has_value());
    const std::unique_ptr<designer::FormDocumentNode> doc2 = std::move(deser1.value());
    assert(doc2 != nullptr);

    // Second serialization: AST2 -> JSON2
    // 第二次序列化: AST2 -> JSON2
    const auto ser2 = designer::FormSerializer::Serialize(*doc2);
    assert(ser2.has_value());
    [[maybe_unused]] const std::string& json2 = ser2.value();

    // Verify deterministic bit-identical JSON equality
    // 驗證確定性雜湊與逐位元完全相等 (Deterministic Equality)
    assert(json1 == json2);

    // Verify AST2 properties and topology are preserved intact
    // 驗證 AST2 屬性與拓撲完全正確
    assert(doc2->GetSettings().className == "ComplexForm");
    assert(doc2->GetSettings().initialSize.width == 1024.0f);
    assert(doc2->GetSettings().startPosition == "CenterScreen");
    assert(doc2->GetSettings().windowState == "Normal");
    assert(!doc2->GetSettings().topmost);
    assert(doc2->GetSettings().showInTaskbar);
    assert(doc2->GetRoot()->GetType() == designer::NodeType::Grid);
    assert(doc2->GetRoot()->GetRowDefinitions().size() == 3);
    assert(doc2->GetRoot()->GetColumnDefinitions().size() == 2);
    assert(doc2->GetRoot()->GetChildCount() == 1);

    designer::WidgetNode* const stack2 = doc2->GetRoot()->GetChild(0);
    assert(stack2 != nullptr);
    assert(stack2->GetType() == designer::NodeType::StackPanel);
    assert(stack2->GetChildCount() == 2);

    [[maybe_unused]] designer::WidgetNode* const btn2 = stack2->GetChild(0);
    assert(btn2 != nullptr);
    assert(btn2->GetProperty("Content")->Get<std::string>().value() == "送出表單");
    assert(btn2->GetEventBindings().size() == 1);
    assert(btn2->GetEventBindings()[0].handlerName == "OnSubmitClicked");
    assert(btn2->GetDataBindings().size() == 1);
    assert(btn2->GetDataBindings()[0].sourcePath == "ViewModel.SubmitLabel");
}

/// <summary>
/// Verifies default-valued properties are omitted during JSON serialization.
/// 驗證序列化時自動剔除未變更之預設屬性。
/// </summary>
static auto TestDefaultValueElision() -> void {
    namespace layout = cppui::layout;
    namespace designer = cppui::designer;
    compat::println("--- Running TestDefaultValueElision ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "rootGrid");

    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "myBtn");
    // Set unmodified default properties
    // 設定未修改之預設屬性
    btn->SetProperty("Width", designer::PropertyValue(0.0));
    btn->SetProperty("Visibility", designer::PropertyValue(layout::Visibility::Visible));
    // Set non-default property
    // 設定非預設屬性
    btn->SetProperty("Content", designer::PropertyValue(std::string("確定")));

    assert(rootGrid->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(rootGrid));

    const auto serRes = designer::FormSerializer::Serialize(doc);
    assert(serRes.has_value());
    [[maybe_unused]] const std::string& json = serRes.value();

    // Verify default value elision: unmodified defaults must not appear in JSON output
    // 驗證預設值剔除：未更動屬性不應被輸出至 JSON 字串中
    assert(json.find("\"Content\": \"確定\"") != std::string::npos);
    assert(json.find("\"Width\"") == std::string::npos);
    assert(json.find("\"Visibility\"") == std::string::npos);
}

/// <summary>
/// Verifies fault-tolerant error reporting for empty, truncated, or schema-violating JSON inputs.
/// 驗證損毀、截斷或違反結構約束之 JSON 輸入容錯處理。
/// </summary>
static auto TestMalformedJsonFaultTolerance() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestMalformedJsonFaultTolerance ---");

    // 1. Empty string
    // 1. 空字串
    [[maybe_unused]] const auto r1 = designer::FormSerializer::Deserialize("");
    assert(!r1.has_value());
    assert(r1.error().code == designer::DesignerErrorCode::InvalidJson);

    // 2. Truncated JSON
    // 2. 未結束之 JSON
    [[maybe_unused]] const auto r2 = designer::FormSerializer::Deserialize("{ \"schemaVersion\": \"1.0.0\", \"root\": {");
    assert(!r2.has_value());
    assert(r2.error().code == designer::DesignerErrorCode::InvalidJson);

    // 3. Missing schemaVersion
    // 3. 缺少 schemaVersion
    [[maybe_unused]] const auto r3 = designer::FormSerializer::Deserialize("{ \"root\": {} }");
    assert(!r3.has_value());
    assert(r3.error().code == designer::DesignerErrorCode::SchemaMismatch);
    assert(r3.error().jsonPointer == "/schemaVersion");

    // 4. Unknown node type
    // 4. 未知節點型別
    [[maybe_unused]] const auto r4 = designer::FormSerializer::Deserialize(R"({
        "schemaVersion": "1.0.0",
        "root": {
            "type": "NonExistentUnknownControl",
            "uuid": "123",
            "id": "bad"
        }
    })");
    assert(!r4.has_value());
    assert(r4.error().code == designer::DesignerErrorCode::InvalidJson);
    assert(r4.error().jsonPointer == "/root/type");

    // 5. Container cardinality violation (Border containing 2 children)
    // 5. 容器基數破壞 (Border 含有 2 個子節點)
    [[maybe_unused]] const auto r5 = designer::FormSerializer::Deserialize(R"({
        "schemaVersion": "1.0.0",
        "root": {
            "type": "Border",
            "uuid": "b1",
            "id": "border1",
            "children": [
                { "type": "Button", "uuid": "btn1", "id": "b1" },
                { "type": "Button", "uuid": "btn2", "id": "b2" }
            ]
        }
    })");
    assert(!r5.has_value());
    assert(r5.error().code == designer::DesignerErrorCode::ContainerFull);
    assert(r5.error().jsonPointer == "/root/children/1");
}

/// <summary>
/// Verifies lossless round-trip serialization for SerialPort and BluetoothPort non-visual components.
/// 驗證 SerialPort 與 BluetoothPort 非視覺元件之無損往返序列化。
/// </summary>
static auto TestSerialAndBluetoothRoundTrip() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestSerialAndBluetoothRoundTrip ---");

    designer::FormDocumentNode doc;
    auto root = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "ioCanvas");

    auto serial = std::make_unique<designer::WidgetNode>(designer::NodeType::SerialPort, "serialPort1");
    serial->SetProperty("PortName", designer::PropertyValue(std::string("COM4")));
    serial->SetProperty("BaudRate", designer::PropertyValue(static_cast<std::int32_t>(57600)));
    serial->SetProperty("Parity", designer::PropertyValue(std::string("Even")));
    serial->AddEventBinding({ "DataReceived", "OnSerialPort1DataReceived" });

    auto bt = std::make_unique<designer::WidgetNode>(designer::NodeType::BluetoothPort, "bluetoothPort1");
    bt->SetProperty("DeviceAddress", designer::PropertyValue(std::string("AA:BB:CC:DD:EE:01")));
    bt->SetProperty("Channel", designer::PropertyValue(static_cast<std::int32_t>(5)));
    bt->SetProperty("Role", designer::PropertyValue(std::string("Server")));
    bt->AddEventBinding({ "ConnectionChanged", "OnBluetoothPort1ConnectionChanged" });

    assert(root->AddChild(std::move(serial)).has_value());
    assert(root->AddChild(std::move(bt)).has_value());
    doc.SetRoot(std::move(root));

    const auto ser1 = designer::FormSerializer::Serialize(doc);
    assert(ser1.has_value());
    auto deser = designer::FormSerializer::Deserialize(ser1.value());
    assert(deser.has_value());
    const auto ser2 = designer::FormSerializer::Serialize(*deser.value());
    assert(ser2.has_value() && ser1.value() == ser2.value());
    assert(deser.value()->GetRoot()->GetChild(0)->GetType() == designer::NodeType::SerialPort);
    assert(deser.value()->GetRoot()->GetChild(1)->GetType() == designer::NodeType::BluetoothPort);
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==================================================");
    compat::println("Starting designer_serialization_test...");
    compat::println("==================================================");

    TestRoundTripLossless();
    TestDefaultValueElision();
    TestMalformedJsonFaultTolerance();
    TestSerialAndBluetoothRoundTrip();

    compat::println("All designer_serialization_test passed successfully!");
    return 0;
}
