// filepath: include/ui/designer/ast/FormDocumentNode.hpp
/**
 * @file FormDocumentNode.hpp
 * @brief Form document root node (FormDocumentNode) and reactive change bus (DesignerEvent).
 *        表單文件根節點 (FormDocumentNode) 與反應式異動匯流排 (Reactive Change Bus)。
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/designer/ast/WidgetNode.hpp"
#include "ui/reactive/Signal.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Distinguishes standalone OS window forms from decoupled reusable pages.
/// 區分獨立視窗外殼表單 (Form) 與解耦可重用畫面 (Page)。
/// </summary>
enum class DocumentKind : std::uint8_t {
    Form, // Standalone app::Form window shell / 獨立 app::Form 視窗
    Page  // Decoupled app::TypedPage<TResult> view / 解耦 app::TypedPage<TResult> 頁面
};

/// <summary>
/// Form metadata and code generation settings.
/// 表單元資料與生成組態 (FormSettings)。
/// </summary>
struct FormSettings {
    DocumentKind documentKind = DocumentKind::Form;
    std::string className = "MainForm";
    std::string targetNamespace = "MyAPP";
    std::string resultType{}; // Optional C++ value type for Page (empty or "void" for no return value) / Page 可選返回型別
    core::Size initialSize{ 800.0f, 600.0f };
    std::string title = "MainForm";
    std::string defaultTheme = "Dark";
    std::string startPosition = "CenterScreen";
    std::string windowState = "Normal";
    bool useMvvm = true;
    bool useIoC = true;
    bool topmost = false;
    bool showInTaskbar = true;
    bool autoSize = false;
    std::string autoSizeMode = "GrowAndShrink";

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other form settings. / 另一份表單組態。</param>
    /// <returns>True if all fields match. / 若所有欄位皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const FormSettings& other) const noexcept -> bool {
        return documentKind == other.documentKind &&
               className == other.className &&
               targetNamespace == other.targetNamespace &&
               resultType == other.resultType &&
               initialSize == other.initialSize &&
               title == other.title &&
               defaultTheme == other.defaultTheme &&
               startPosition == other.startPosition &&
               windowState == other.windowState &&
               useMvvm == other.useMvvm &&
               useIoC == other.useIoC &&
               topmost == other.topmost &&
               showInTaskbar == other.showInTaskbar &&
               autoSize == other.autoSize &&
               autoSizeMode == other.autoSizeMode;
    }

    /// <summary>
    /// Inequality comparison operator.
    /// 不相等性比較運算子。
    /// </summary>
    /// <param name="other">Other form settings. / 另一份表單組態。</param>
    /// <returns>True if any field differs. / 若有任何欄位不同則回傳 true。</returns>
    COMPAT_NODISCARD auto operator!=(const FormSettings& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// Payload emitted when a child node is added.
/// 節點新增通知載荷。
/// </summary>
struct NodeAddedPayload {
    std::string parentUuid;
    std::string childUuid;
    std::size_t index = 0;
};

/// <summary>
/// Payload emitted when a child node is removed.
/// 節點移除通知載荷。
/// </summary>
struct NodeRemovedPayload {
    std::string parentUuid;
    std::string childUuid;
};

/// <summary>
/// Payload emitted when a node is moved to another parent or index.
/// 節點搬移通知載荷。
/// </summary>
struct NodeMovedPayload {
    std::string nodeUuid;
    std::string oldParentUuid;
    std::string newParentUuid;
    std::size_t newIndex = 0;
};

/// <summary>
/// Payload emitted when a node property or attached property changes.
/// 屬性變更通知載荷。
/// </summary>
struct PropertyChangedPayload {
    std::string nodeUuid;
    std::string propertyName;
    PropertyValue oldValue;
    PropertyValue newValue;
};

/// <summary>
/// Payload emitted when form settings change.
/// 表單組態變更通知載荷。
/// </summary>
struct FormSettingsChangedPayload {
    FormSettings oldSettings;
    FormSettings newSettings;
};

/// <summary>
/// Reactive event notification channel integrating reactive::Connection and core::LifetimeToken
/// to guarantee dangling-callback-free event dispatch.
/// 反應式事件通知通道 (DesignerEvent)。
/// 整合 reactive::Connection 與 core::LifetimeToken，提供無懸空回呼保證之事件推播。
/// </summary>
template <typename Payload>
class DesignerEvent {
public:
    using Callback = std::function<void(const Payload&)>;

    /// <summary>
    /// Subscribes a callback to this event channel.
    /// 訂閱此事件通知通道之回呼函式。
    /// </summary>
    /// <param name="callback">Callback to invoke on notification. / 通知時呼叫之回呼。</param>
    /// <returns>Connection handle used to unsubscribe. / 用於取消訂閱之連線控制代碼。</returns>
    auto Connect(Callback callback) -> reactive::Connection {
        const std::size_t id = ++m_nextId;
        m_listeners.emplace_back(id, std::move(callback));
        const core::LifetimeToken token = m_lifetimeToken;
        DesignerEvent* const self = this;
        return reactive::Connection([self, token, id]() -> void {
            if (token.IsAlive()) {
                self->Disconnect(id);
            }
        });
    }

    /// <summary>
    /// Subscribes a callback guarded by a caller-owned LifetimeToken.
    /// 訂閱受外部 LifetimeToken 保護之回呼函式。
    /// </summary>
    /// <param name="token">Lifetime token guarding callback execution. / 保護回呼執行之生命週期權杖。</param>
    /// <param name="callback">Callback to invoke when token is alive. / 權杖有效時呼叫之回呼。</param>
    /// <returns>Connection handle used to unsubscribe. / 用於取消訂閱之連線控制代碼。</returns>
    auto Connect(core::LifetimeToken token, Callback callback) -> reactive::Connection {
        return Connect([token, cb = std::move(callback)](const Payload& payload) -> void {
            if (token.IsAlive()) {
                cb(payload);
            }
        });
    }

    /// <summary>
    /// Broadcasts a payload snapshot to all registered listeners.
    /// 廣播載荷快照至所有已註冊之監聽器。
    /// </summary>
    /// <param name="payload">Event payload data. / 事件載荷資料。</param>
    auto Notify(const Payload& payload) -> void {
        // Copy listener list to prevent iterator invalidation if a callback disconnects
        // 複製一份監聽器列表，防止回呼中呼叫 Disconnect 引發容器迭代器失效
        const auto listenersCopy = m_listeners;
        for (const auto& entry : listenersCopy) {
            if (entry.second) {
                entry.second(payload);
            }
        }
    }

    /// <summary>
    /// Disconnects a listener by subscription ID.
    /// 依訂閱編號中斷監聽器連線。
    /// </summary>
    /// <param name="id">Subscription identifier. / 訂閱編號。</param>
    auto Disconnect(const std::size_t id) -> void {
        const auto it = compat::ranges::find_if(
            m_listeners,
            [id](const std::pair<std::size_t, Callback>& entry) noexcept -> bool {
                return entry.first == id;
            }
        );
        if (it != m_listeners.end()) {
            m_listeners.erase(it);
        }
    }

    /// <summary>
    /// Destructor invalidating lifetime token for outstanding connections.
    /// 解構子，使所有既有連線之生命週期權杖失效。
    /// </summary>
    ~DesignerEvent() {
        m_lifetimeToken.Invalidate();
    }

private:
    std::vector<std::pair<std::size_t, Callback>> m_listeners;
    std::size_t m_nextId = 0;
    core::LifetimeToken m_lifetimeToken{ core::LifetimeToken::Create() };
};

/// <summary>
/// Form document root node (FormDocumentNode).
/// Serves as the top-level domain model and Single Source of Truth (SSOT) for the Designer,
/// embedding a reactive change bus for fine-grained property and topology broadcasts.
/// 表單文件根節點 (FormDocumentNode)。
/// 作為 Designer 的頂層領域模型與單一真實來源 (SSOT)。
/// 內建反應式變更匯流排，支援細粒度屬性與拓撲異動廣播。
/// </summary>
class CPPUI_API FormDocumentNode {
public:
    /// <summary>
    /// Default constructs an empty form document.
    /// 預設建構空白表單文件。
    /// </summary>
    FormDocumentNode();

    /// <summary>
    /// Constructs a form document with custom settings.
    /// 以自訂表單組態建構文件。
    /// </summary>
    /// <param name="settings">Initial form settings. / 初始表單組態。</param>
    explicit FormDocumentNode(FormSettings settings);

    /// <summary>
    /// Destructor defined in .cpp where Impl is complete.
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~FormDocumentNode();

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    FormDocumentNode(FormDocumentNode&& other) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source document to move from. / 來源移動文件。</param>
    /// <returns>Reference to this document. / 本文件之參考。</returns>
    auto operator=(FormDocumentNode&& other) noexcept -> FormDocumentNode&;

    FormDocumentNode(const FormDocumentNode&) = delete;
    auto operator=(const FormDocumentNode&) -> FormDocumentNode& = delete;

    // --- Document Identity / 文件識別碼 ---

    /// <summary>
    /// Gets the unique persistent identifier for this document inside a ProjectDocument.
    /// 取得此文件於多頁面專案中之唯一持久識別碼。
    /// </summary>
    /// <returns>Document ID string reference. / 文件識別碼字串參考。</returns>
    COMPAT_NODISCARD auto GetDocumentId() const noexcept -> const std::string&;

    /// <summary>
    /// Sets the document identifier (ignored when empty).
    /// 設定文件識別碼（空字串將忽略）。
    /// </summary>
    /// <param name="id">Non-empty document identifier. / 非空文件識別碼。</param>
    auto SetDocumentId(compat::string_view id) -> void;

    // --- Form Settings Access / 表單組態存取 ---

    /// <summary>
    /// Gets the current form settings.
    /// 取得目前表單組態。
    /// </summary>
    /// <returns>Const reference to FormSettings. / FormSettings 常數參考。</returns>
    COMPAT_NODISCARD auto GetSettings() const noexcept -> const FormSettings&;

    /// <summary>
    /// Updates form settings and notifies listeners if changed.
    /// 更新表單組態，若有變更則發送異動通知。
    /// </summary>
    /// <param name="settings">New form settings. / 新表單組態。</param>
    auto SetSettings(FormSettings settings) -> void;

    // --- Root Container Operations / 根容器操作 ---

    /// <summary>
    /// Gets a non-owning pointer to the root widget node.
    /// 取得根控制項節點指標。
    /// </summary>
    /// <returns>Root node pointer or nullptr. / 根節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetRoot() noexcept -> WidgetNode*;

    /// <summary>
    /// Gets a const non-owning pointer to the root widget node.
    /// 取得唯讀根控制項節點指標。
    /// </summary>
    /// <returns>Const root node pointer or nullptr. / 唯讀根節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetRoot() const noexcept -> const WidgetNode*;

    /// <summary>
    /// Replaces the root widget node.
    /// 設定並取代根控制項節點。
    /// </summary>
    /// <param name="root">New root node unique_ptr. / 新根節點唯一指標。</param>
    auto SetRoot(std::unique_ptr<WidgetNode> root) -> void;

    /// <summary>
    /// Releases and returns ownership of the root widget node.
    /// 釋放並取回根控制項節點之唯一擁有權。
    /// </summary>
    /// <returns>Previous root unique_ptr. / 原根節點唯一指標。</returns>
    auto TakeRoot() noexcept -> std::unique_ptr<WidgetNode>;

    // --- Document-wide Node Lookup / 全域節點檢索 ---

    /// <summary>
    /// Finds a node anywhere in the document by UUID.
    /// 依 UUID 於整份文件中檢索節點。
    /// </summary>
    /// <param name="uuid">Target UUID. / 目標 UUID。</param>
    /// <returns>Matching node pointer or nullptr. / 符合之節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByUuid(compat::string_view uuid) noexcept -> WidgetNode*;

    /// <summary>
    /// Finds a const node anywhere in the document by UUID.
    /// 依 UUID 於整份文件中唯讀檢索節點。
    /// </summary>
    /// <param name="uuid">Target UUID. / 目標 UUID。</param>
    /// <returns>Matching const node pointer or nullptr. / 符合之唯讀節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByUuid(compat::string_view uuid) const noexcept -> const WidgetNode*;

    /// <summary>
    /// Finds a node anywhere in the document by identifier name.
    /// 依變數名稱於整份文件中檢索節點。
    /// </summary>
    /// <param name="name">Target identifier name. / 目標變數名稱。</param>
    /// <returns>Matching node pointer or nullptr. / 符合之節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByName(compat::string_view name) noexcept -> WidgetNode*;

    /// <summary>
    /// Finds a const node anywhere in the document by identifier name.
    /// 依變數名稱於整份文件中唯讀檢索節點。
    /// </summary>
    /// <param name="name">Target identifier name. / 目標變數名稱。</param>
    /// <returns>Matching const node pointer or nullptr. / 符合之唯讀節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByName(compat::string_view name) const noexcept -> const WidgetNode*;

    // --- Reactive Change Bus / 反應式信號通道 (Reactive Change Bus) ---

    /// <summary>
    /// Gets the node-added reactive signal channel.
    /// 取得節點新增反應式信號通道。
    /// </summary>
    /// <returns>Reference to NodeAdded signal. / 節點新增信號參考。</returns>
    auto NodeAddedSignal() noexcept -> DesignerEvent<NodeAddedPayload>&;

    /// <summary>
    /// Gets the node-removed reactive signal channel.
    /// 取得節點移除反應式信號通道。
    /// </summary>
    /// <returns>Reference to NodeRemoved signal. / 節點移除信號參考。</returns>
    auto NodeRemovedSignal() noexcept -> DesignerEvent<NodeRemovedPayload>&;

    /// <summary>
    /// Gets the node-moved reactive signal channel.
    /// 取得節點搬移反應式信號通道。
    /// </summary>
    /// <returns>Reference to NodeMoved signal. / 節點搬移信號參考。</returns>
    auto NodeMovedSignal() noexcept -> DesignerEvent<NodeMovedPayload>&;

    /// <summary>
    /// Gets the property-changed reactive signal channel.
    /// 取得屬性變更反應式信號通道。
    /// </summary>
    /// <returns>Reference to PropertyChanged signal. / 屬性變更信號參考。</returns>
    auto PropertyChangedSignal() noexcept -> DesignerEvent<PropertyChangedPayload>&;

    /// <summary>
    /// Gets the settings-changed reactive signal channel.
    /// 取得表單組態變更反應式信號通道。
    /// </summary>
    /// <returns>Reference to SettingsChanged signal. / 表單組態變更信號參考。</returns>
    auto SettingsChangedSignal() noexcept -> DesignerEvent<FormSettingsChangedPayload>&;

    // --- Cloning / 複製 ---

    /// <summary>
    /// Deep clones the form document and its entire AST.
    /// 深層複製整份表單文件與其完整 AST。
    /// </summary>
    /// <param name="generateNewUuids">If true, assigns new UUIDs to cloned nodes. / 若為 true 則為複製節點產生全新 UUID。</param>
    /// <returns>Cloned document unique_ptr. / 複製後之文件唯一指標。</returns>
    COMPAT_NODISCARD auto Clone(bool generateNewUuids = false) const -> std::unique_ptr<FormDocumentNode>;

private:
    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace designer
} // namespace cppui
