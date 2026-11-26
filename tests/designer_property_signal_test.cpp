// filepath: tests/designer_property_signal_test.cpp
/**
 * @file designer_property_signal_test.cpp
 * @brief Unit tests for PropertyValue type safety, attached properties, theme tokens,
 *        reactive signal change bus, LifetimeToken safety, and preview window signal unsubscription.
 *        PropertyValue 型別安全、附加屬性、主題 Token 與反應式 Signal 匯流排測試。
 */

#include "compat/Compat.hpp"
#include "ui/Designer.hpp"
#include "ui/core/LifetimeToken.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>

namespace {

/// <summary>
/// Verifies PropertyValue type checking, safe extraction, and string serialization.
/// 驗證 PropertyValue 型別安全檢查、提取與字串轉換。
/// </summary>
static auto TestPropertyValueTypeSafetyAndConversions() -> void {
    namespace core = cppui::core;
    namespace designer = cppui::designer;
    compat::println("--- Running TestPropertyValueTypeSafetyAndConversions ---");

    const designer::PropertyValue vInt(static_cast<std::int32_t>(42));
    assert(vInt.Is<std::int32_t>());
    assert(!vInt.Is<std::string>());
    assert(vInt.Get<std::int32_t>().value() == 42);
    assert(!vInt.Get<std::string>().has_value());
    assert(vInt.Get<std::string>().error().code == designer::DesignerErrorCode::TypeMismatch);
    assert(vInt.ToString() == "42");

    const designer::PropertyValue vTh(core::Thickness(4.0f, 8.0f, 12.0f, 16.0f));
    assert(vTh.Is<core::Thickness>());
    assert(vTh.Get<core::Thickness>().value().right == 12.0f);
    assert(vTh.ToString() == "4,8,12,16");

    const designer::PropertyValue vColor(core::Color{ 255, 0, 128, 255 });
    assert(vColor.Is<core::Color>());
    assert(vColor.ToString() == "#ffff0080");

    designer::ThemeTokenRef tok;
    tok.tokenType = designer::ThemeTokenType::Color;
    tok.tokenName = "accentPrimary";
    const designer::PropertyValue vToken(tok);
    assert(vToken.Is<designer::ThemeTokenRef>());
    assert(vToken.Get<designer::ThemeTokenRef>().value().tokenName == "accentPrimary");
    assert(vToken.ToString() == "@Theme:accentPrimary");
}

/// <summary>
/// Verifies PropertyMetadataRegistry default property lookups and comparison helpers.
/// 驗證 PropertyMetadataRegistry 預設屬性查詢與預設值判斷。
/// </summary>
static auto TestPropertyDescriptorDefaultValues() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestPropertyDescriptorDefaultValues ---");

    // Verify Button default properties
    // 驗證 Button 預設屬性
    const auto btnContent = designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::Button, "Content");
    assert(btnContent.has_value());
    assert(btnContent->Get<std::string>().value() == "");

    assert(designer::PropertyMetadataRegistry::IsDefaultValue(
        designer::NodeType::Button, "Content", designer::PropertyValue(std::string(""))
    ));
    assert(!designer::PropertyMetadataRegistry::IsDefaultValue(
        designer::NodeType::Button, "Content", designer::PropertyValue(std::string("送出"))
    ));

    // Verify TextBlock default properties
    // 驗證 TextBlock 預設屬性
    const auto tbFontSize = designer::PropertyMetadataRegistry::GetDefaultValue(designer::NodeType::TextBlock, "FontSize");
    assert(tbFontSize.has_value());
    assert(tbFontSize->Get<double>().value() == 14.0);
}

/// <summary>
/// Verifies AttachedProperties schema validation for Grid, Canvas, and ToolTip properties.
/// 驗證 Grid、Canvas 與 ToolTip 附加屬性型別與邊界驗證。
/// </summary>
static auto TestAttachedPropertiesValidation() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestAttachedPropertiesValidation ---");

    // Grid.Row
    assert(designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRow, designer::PropertyValue(static_cast<std::int32_t>(0))
    ).has_value());
    assert(designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRow, designer::PropertyValue(static_cast<std::int32_t>(3))
    ).has_value());
    assert(!designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRow, designer::PropertyValue(static_cast<std::int32_t>(-1))
    ).has_value());
    assert(!designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRow, designer::PropertyValue(std::string("invalid"))
    ).has_value());

    // Grid.RowSpan
    assert(designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRowSpan, designer::PropertyValue(static_cast<std::int32_t>(1))
    ).has_value());
    assert(!designer::AttachedProperties::Validate(
        designer::AttachedProperties::GridRowSpan, designer::PropertyValue(static_cast<std::int32_t>(0))
    ).has_value());

    // Canvas.Left
    assert(designer::AttachedProperties::Validate(
        designer::AttachedProperties::CanvasLeft, designer::PropertyValue(120.5)
    ).has_value());
    assert(!designer::AttachedProperties::Validate(
        designer::AttachedProperties::CanvasLeft, designer::PropertyValue(true)
    ).has_value());

    // ToolTip.Text
    assert(designer::AttachedProperties::Validate(
        designer::AttachedProperties::ToolTipText, designer::PropertyValue(std::string("提示資訊"))
    ).has_value());
}

/// <summary>
/// Verifies reactive signal bus notifications for NodeAdded and PropertyChanged events.
/// 驗證反應式 Signal 匯流排之節點新增與屬性變更通知。
/// </summary>
static auto TestReactiveSignalChangeBus() -> void {
    namespace designer = cppui::designer;
    compat::println("--- Running TestReactiveSignalChangeBus ---");

    designer::FormDocumentNode doc;
    auto rootGrid = std::make_unique<designer::WidgetNode>(designer::NodeType::Grid, "grid1");
    const std::string rootUuid = rootGrid->GetUuid();
    doc.SetRoot(std::move(rootGrid));

    std::int32_t addCount = 0;
    std::string lastAddedUuid;
    auto connAdd = doc.NodeAddedSignal().Connect([&](const designer::NodeAddedPayload& payload) -> void {
        addCount++;
        lastAddedUuid = payload.childUuid;
    });

    std::int32_t propChangeCount = 0;
    std::string lastPropName;
    auto connProp = doc.PropertyChangedSignal().Connect([&](const designer::PropertyChangedPayload& payload) -> void {
        propChangeCount++;
        lastPropName = payload.propertyName;
    });

    // Notify node added
    // 觸發新增節點通知
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "button1");
    const std::string btnUuid = btn->GetUuid();
    assert(doc.GetRoot()->AddChild(std::move(btn)).has_value());
    doc.NodeAddedSignal().Notify({ rootUuid, btnUuid, 0 });

    assert(addCount == 1);
    assert(lastAddedUuid == btnUuid);

    // Notify property changed
    // 觸發屬性修改通知
    doc.PropertyChangedSignal().Notify({
        btnUuid, "Content", designer::PropertyValue(std::string("")), designer::PropertyValue(std::string("確定"))
    });
    assert(propChangeCount == 1);
    assert(lastPropName == "Content");

    connAdd.Disconnect();
    connProp.Disconnect();
}

/// <summary>
/// Verifies LifetimeToken invalidation stops dangling callback invocation.
/// 驗證 LifetimeToken 失效後可阻斷懸空回呼觸發。
/// </summary>
static auto TestLifetimeTokenProtection() -> void {
    namespace core = cppui::core;
    namespace designer = cppui::designer;
    compat::println("--- Running TestLifetimeTokenProtection ---");

    designer::FormDocumentNode doc;
    std::int32_t triggerCount = 0;

    core::LifetimeToken token = core::LifetimeToken::Create();
    doc.PropertyChangedSignal().Connect(token, [&](const designer::PropertyChangedPayload&) -> void {
        triggerCount++;
    });

    // Fires normally while token is valid
    // Token 存活期內，能正常觸發
    doc.PropertyChangedSignal().Notify({ "uuid", "Width", designer::PropertyValue(0.0), designer::PropertyValue(100.0) });
    assert(triggerCount == 1);

    // Invalidate token (simulating host destruction)
    // 使 Token 失效 (模擬宿主物件解構時呼叫 Invalidate)
    token.Invalidate();

    // Must not receive notifications or trigger dangling callbacks after invalidation
    // Token 失效後，不應再收到通知，且絕不觸發 Dangling Callback
    doc.PropertyChangedSignal().Notify({ "uuid", "Width", designer::PropertyValue(100.0), designer::PropertyValue(200.0) });
    assert(triggerCount == 1);
}

/// <summary>
/// Verifies CodePreviewWindow and LiveCodePreviewPanel cleanly unsubscribe on destruction (0 UAF).
/// 驗證 CodePreviewWindow 與 LiveCodePreviewPanel 解構時自動退訂信號，杜絕 UAF。
/// </summary>
static auto TestCodePreviewWindowLifecycleAndSignalUnsubscribe() -> void {
    namespace designer = cppui::designer;
    namespace preview = cppui::designer::preview;
    namespace surface = cppui::designer::surface;
    compat::println("--- Running TestCodePreviewWindowLifecycleAndSignalUnsubscribe ---");

    designer::FormDocumentNode doc;
    auto rootCanvas = std::make_unique<designer::WidgetNode>(designer::NodeType::Canvas, "rootCanvas");
    auto btn = std::make_unique<designer::WidgetNode>(designer::NodeType::Button, "btn1");
    const std::string btnUuid = btn->GetUuid();
    assert(rootCanvas->AddChild(std::move(btn)).has_value());
    doc.SetRoot(std::move(rootCanvas));

    surface::SelectionModel sm;

    // 1. Construct, connect, and destroy CodePreviewWindow in an inner scope
    // 1. 驗證 CodePreviewWindow 於獨立作用域中建構、連線並解構
    {
        const auto previewWin = std::make_shared<preview::CodePreviewWindow>(&doc, &sm);
        previewWin->RefreshCode();
        assert(!previewWin->GetCurrentCode().empty());
        // Scope exits: previewWin destroys -> Impl destroys -> ScopedConnection disconnects + LifetimeToken invalidates
        // 作用域結束，previewWin 析構 -> Impl 析構 -> ScopedConnection 自動 Disconnect + LifetimeToken 失效
    }

    // 2. Broadcast changes after destruction (simulating InspectorPanel mutations; UAF would crash ASan if unsubscribed failed)
    // 2. 視窗解構後觸發屬性廣播 (若信號未取消註冊，殘留 lambda 會引發 Heap-use-after-free)
    doc.PropertyChangedSignal().Notify({ btnUuid, "Width", designer::PropertyValue(100.0), designer::PropertyValue(200.0) });
    doc.NodeAddedSignal().Notify({ "rootCanvas", "btn2", 1 });
    doc.NodeMovedSignal().Notify({ btnUuid, "rootCanvas", "rootCanvas", 1 });
    doc.NodeRemovedSignal().Notify({ "rootCanvas", "btn2" });
    doc.SettingsChangedSignal().Notify({ doc.GetSettings(), doc.GetSettings() });

    // 3. Construct and destroy LiveCodePreviewPanel in an inner scope
    // 3. 驗證 LiveCodePreviewPanel 於獨立作用域中建構並解構
    {
        const auto previewPanel = std::make_shared<preview::LiveCodePreviewPanel>(&doc, &sm);
        previewPanel->SetViewMode(preview::PreviewViewMode::ClassicSource);
        assert(!previewPanel->GetActiveCodeText().empty());
        // Scope exits: ScopedConnection automatically disconnects
        // 作用域結束，previewPanel 析構 -> ScopedConnection 自動 Disconnect
    }

    // 4. Broadcast again after panel destruction
    // 4. 面板解構後再次觸發廣播
    doc.PropertyChangedSignal().Notify({ btnUuid, "Height", designer::PropertyValue(50.0), designer::PropertyValue(80.0) });
    doc.SettingsChangedSignal().Notify({ doc.GetSettings(), doc.GetSettings() });

    compat::println("  [PASS] CodePreviewWindow & LiveCodePreviewPanel lifecycle unsubscription verified (0 UAF).");
}

} // anonymous namespace

int main() {
    // Configure unbuffered stdout for immediate crash diagnostics
    // 設定無緩衝標準輸出以確保崩潰前診斷訊息立即輸出
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    compat::println("==================================================");
    compat::println("Starting designer_property_signal_test...");
    compat::println("==================================================");

    TestPropertyValueTypeSafetyAndConversions();
    TestPropertyDescriptorDefaultValues();
    TestAttachedPropertiesValidation();
    TestReactiveSignalChangeBus();
    TestLifetimeTokenProtection();
    TestCodePreviewWindowLifecycleAndSignalUnsubscribe();

    compat::println("All designer_property_signal_test passed successfully!");
    return 0;
}
