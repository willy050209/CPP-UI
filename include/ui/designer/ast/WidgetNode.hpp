// filepath: include/ui/designer/ast/WidgetNode.hpp
/**
 * @file WidgetNode.hpp
 * @brief Public declaration of the CPPUI Designer AST widget tree node with Pimpl deep constness.
 *        CPPUI Designer AST 控制項樹節點公開宣告 (Pimpl 深常數性保證)。
 */

#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "compat/Compat.hpp"
#include "compat/PropagateConst.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"
#include "ui/layout/Grid.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Control tree node class (WidgetNode).
/// Encapsulates an immutable UUID, C++ identifier name, property dictionary, attached properties,
/// event/MVVM bindings, and child nodes using the Pimpl idiom with compat::propagate_const.
/// 控制項樹節點類別 (WidgetNode)。
/// 封裝個別 UI 元件之不可變 UUID、C++ 變數名稱、屬性字典、附加屬性、事件/MVVM 綁定及子節點集合。
/// 採用現代 Pimpl 慣用法搭配 compat::propagate_const，維持嚴格 ABI 防火牆。
/// </summary>
class CPPUI_API WidgetNode {
public:
    /// <summary>
    /// Constructs a node of the given type with an auto-generated UUID.
    /// 建構指定型別之節點，自動生成唯一 UUID。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <param name="name">C++ variable identifier name. / C++ 變數識別字名稱。</param>
    explicit WidgetNode(NodeType type, std::string name = "");

    /// <summary>
    /// Constructs a node with an explicit UUID and name (used for deserialization and restoration).
    /// 指定 UUID 與名稱建構節點 (用於反序列化與深層復原)。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <param name="uuid">Unique UUID string. / 唯一 UUID 字串。</param>
    /// <param name="name">C++ variable identifier name. / C++ 變數識別字名稱。</param>
    WidgetNode(NodeType type, std::string uuid, std::string name);

    /// <summary>
    /// Destructor defined in .cpp where Impl is complete.
    /// 解構子，於 .cpp 完整型別處實作。
    /// </summary>
    ~WidgetNode();

    /// <summary>
    /// Move constructor.
    /// 移動建構子。
    /// </summary>
    WidgetNode(WidgetNode&& other) noexcept;

    /// <summary>
    /// Move assignment operator.
    /// 移動賦值運算子。
    /// </summary>
    /// <param name="other">Source node to move from. / 來源移動節點。</param>
    /// <returns>Reference to this node. / 本節點之參考。</returns>
    auto operator=(WidgetNode&& other) noexcept -> WidgetNode&;

    // Disallow direct copy; use Clone() for explicit deep copy / 禁止直接拷貝，需透過 Clone() 明確進行深拷貝
    WidgetNode(const WidgetNode&) = delete;
    auto operator=(const WidgetNode&) -> WidgetNode& = delete;

    /// <summary>
    /// Gets the node type.
    /// 取得節點型別。
    /// </summary>
    /// <returns>Node type enum. / 節點型別列舉。</returns>
    COMPAT_NODISCARD auto GetType() const noexcept -> NodeType;

    /// <summary>
    /// Gets the immutable node UUID.
    /// 取得節點不可變 UUID。
    /// </summary>
    /// <returns>Const reference to UUID string. / UUID 字串常數參考。</returns>
    COMPAT_NODISCARD auto GetUuid() const noexcept -> const std::string&;

    /// <summary>
    /// Gets the C++ variable name.
    /// 取得 C++ 變數名稱。
    /// </summary>
    /// <returns>Const reference to name string. / 變數名稱常數參考。</returns>
    COMPAT_NODISCARD auto GetName() const noexcept -> const std::string&;

    /// <summary>
    /// Sets the C++ variable name.
    /// 設定 C++ 變數名稱。
    /// </summary>
    /// <param name="name">New identifier name. / 新名稱。</param>
    auto SetName(std::string name) -> void;

    /// <summary>
    /// Gets the container category for this node's type.
    /// 取得容器分類。
    /// </summary>
    /// <returns>Container category enum. / 容器分類列舉。</returns>
    COMPAT_NODISCARD auto GetCategory() const noexcept -> ContainerCategory;

    // --- Property System / 屬性系統 (Properties) ---

    /// <summary>
    /// Sets an own property on this node.
    /// 設定自身屬性。
    /// </summary>
    /// <param name="name">Property name. / 屬性名稱。</param>
    /// <param name="value">Property value. / 屬性值。</param>
    auto SetProperty(std::string name, PropertyValue value) -> void;

    /// <summary>
    /// Queries an own property value by name.
    /// 查詢自身屬性數值。
    /// </summary>
    /// <param name="name">Property name. / 屬性名稱。</param>
    /// <returns>Property value if present, or nullopt. / 若存在回傳屬性值，否則回傳 nullopt。</returns>
    COMPAT_NODISCARD auto GetProperty(compat::string_view name) const -> compat::optional<PropertyValue>;

    /// <summary>
    /// Removes an own property by name.
    /// 移除自身屬性。
    /// </summary>
    /// <param name="name">Property name. / 屬性名稱。</param>
    /// <returns>True if removed. / 若成功移除則回傳 true。</returns>
    auto RemoveProperty(compat::string_view name) -> bool;

    /// <summary>
    /// Gets a const view of all own properties.
    /// 取得全體屬性字典視圖。
    /// </summary>
    /// <returns>Const reference to property map. / 屬性字典常數參考。</returns>
    COMPAT_NODISCARD auto GetAllProperties() const noexcept -> const std::unordered_map<std::string, PropertyValue>&;

    // --- Attached Property System / 附加屬性系統 (Attached Properties) ---

    /// <summary>
    /// Sets an attached property (e.g., Grid.Row).
    /// 設定附加屬性 (例如 Grid.Row)。
    /// </summary>
    /// <param name="name">Attached property name. / 附加屬性名稱。</param>
    /// <param name="value">Property value. / 屬性值。</param>
    auto SetAttachedProperty(std::string name, PropertyValue value) -> void;

    /// <summary>
    /// Queries an attached property value by name.
    /// 查詢附加屬性數值。
    /// </summary>
    /// <param name="name">Attached property name. / 附加屬性名稱。</param>
    /// <returns>Property value if present, or nullopt. / 若存在回傳屬性值，否則回傳 nullopt。</returns>
    COMPAT_NODISCARD auto GetAttachedProperty(compat::string_view name) const -> compat::optional<PropertyValue>;

    /// <summary>
    /// Removes an attached property by name.
    /// 移除附加屬性。
    /// </summary>
    /// <param name="name">Attached property name. / 附加屬性名稱。</param>
    /// <returns>True if removed. / 若成功移除則回傳 true。</returns>
    auto RemoveAttachedProperty(compat::string_view name) -> bool;

    /// <summary>
    /// Gets a const view of all attached properties.
    /// 取得全體附加屬性字典視圖。
    /// </summary>
    /// <returns>Const reference to attached property map. / 附加屬性字典常數參考。</returns>
    COMPAT_NODISCARD auto GetAllAttachedProperties() const noexcept -> const std::unordered_map<std::string, PropertyValue>&;

    // --- Hierarchy & Children / 拓撲結構與子節點操作 (Hierarchy & Children) ---

    /// <summary>
    /// Gets a non-owning pointer to the parent container.
    /// 取得弱指向之父容器指標。
    /// </summary>
    /// <returns>Parent pointer or nullptr. / 父容器指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetParent() noexcept -> WidgetNode*;

    /// <summary>
    /// Gets a const non-owning pointer to the parent container.
    /// 取得唯讀弱指向之父容器指標。
    /// </summary>
    /// <returns>Const parent pointer or nullptr. / 唯讀父容器指標或 nullptr。</returns>
    COMPAT_NODISCARD auto GetParent() const noexcept -> const WidgetNode*;

    /// <summary>
    /// Sets the parent pointer (for internal topology maintenance).
    /// 設定父節點指標 (內部拓撲維護專用)。
    /// </summary>
    /// <param name="parent">Parent node pointer. / 父節點指標。</param>
    auto SetParent(WidgetNode* parent) noexcept -> void;

    /// <summary>
    /// Gets the current number of child nodes.
    /// 取得目前子節點數量。
    /// </summary>
    /// <returns>Number of children. / 子節點數量。</returns>
    COMPAT_NODISCARD auto GetChildCount() const noexcept -> std::size_t;

    /// <summary>
    /// Accesses a child node by index.
    /// 依索引存取子節點。
    /// </summary>
    /// <param name="index">Zero-based child index. / 從 0 起算之子節點索引。</param>
    /// <returns>Child pointer or nullptr if out of bounds. / 子節點指標，若越界則回傳 nullptr。</returns>
    COMPAT_NODISCARD auto GetChild(std::size_t index) noexcept -> WidgetNode*;

    /// <summary>
    /// Accesses a const child node by index.
    /// 依索引唯讀存取子節點。
    /// </summary>
    /// <param name="index">Zero-based child index. / 從 0 起算之子節點索引。</param>
    /// <returns>Const child pointer or nullptr if out of bounds. / 唯讀子節點指標，若越界則回傳 nullptr。</returns>
    COMPAT_NODISCARD auto GetChild(std::size_t index) const noexcept -> const WidgetNode*;

    /// <summary>
    /// Gets the owning vector of child nodes.
    /// 取得所有子節點之擁有權清單。
    /// </summary>
    /// <returns>Const reference to children vector. / 子節點清單常數參考。</returns>
    COMPAT_NODISCARD auto GetChildren() const noexcept -> const std::vector<std::unique_ptr<WidgetNode>>&;

    /// <summary>
    /// Appends a child node at the end (automatically validated via CardinalityValidator).
    /// 於末端新增子節點 (自動觸發 CardinalityValidator 檢查)。
    /// </summary>
    /// <param name="child">Child node unique_ptr. / 子節點唯一指標。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD auto AddChild(std::unique_ptr<WidgetNode> child) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Inserts a child node at the specified index (automatically validated via CardinalityValidator).
    /// 於指定索引插入子節點 (自動觸發 CardinalityValidator 檢查)。
    /// </summary>
    /// <param name="index">Insertion index. / 插入位置索引。</param>
    /// <param name="child">Child node unique_ptr. / 子節點唯一指標。</param>
    /// <returns>Void on success or DesignerError. / 成功回傳 void，否則回傳錯誤。</returns>
    COMPAT_NODISCARD auto InsertChild(std::size_t index, std::unique_ptr<WidgetNode> child) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Removes a child node at index and returns its ownership.
    /// 依索引移除子節點並取回唯一擁有權。
    /// </summary>
    /// <param name="index">Child index. / 子節點索引。</param>
    /// <returns>Removed child unique_ptr or DesignerError. / 被移除之子節點或錯誤。</returns>
    COMPAT_NODISCARD auto RemoveChild(std::size_t index) -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError>;

    /// <summary>
    /// Removes a child node by UUID and returns its ownership.
    /// 依 UUID 移除子節點並取回唯一擁有權。
    /// </summary>
    /// <param name="uuid">Target child UUID. / 目標子節點 UUID。</param>
    /// <returns>Removed child unique_ptr or DesignerError. / 被移除之子節點或錯誤。</returns>
    COMPAT_NODISCARD auto RemoveChildByUuid(compat::string_view uuid) -> compat::expected<std::unique_ptr<WidgetNode>, DesignerError>;

    /// <summary>
    /// Finds the index of a direct child node.
    /// 查詢指定子節點之索引位置。
    /// </summary>
    /// <param name="child">Child pointer to locate. / 欲查詢之子節點指標。</param>
    /// <returns>Zero-based index if found, or nullopt. / 若找到回傳索引，否則回傳 nullopt。</returns>
    COMPAT_NODISCARD auto IndexOfChild(const WidgetNode* child) const noexcept -> compat::optional<std::size_t>;

    // --- Grid Definitions / 網格專屬定義 (Grid Definitions) ---

    /// <summary>
    /// Gets Grid row definitions.
    /// 取得 Grid 列定義清單。
    /// </summary>
    /// <returns>Const reference to row definitions. / 列定義清單常數參考。</returns>
    COMPAT_NODISCARD auto GetRowDefinitions() const noexcept -> const std::vector<layout::RowDefinition>&;

    /// <summary>
    /// Sets Grid row definitions.
    /// 設定 Grid 列定義清單。
    /// </summary>
    /// <param name="defs">Row definitions vector. / 列定義清單。</param>
    auto SetRowDefinitions(std::vector<layout::RowDefinition> defs) -> void;

    /// <summary>
    /// Gets Grid column definitions.
    /// 取得 Grid 欄定義清單。
    /// </summary>
    /// <returns>Const reference to column definitions. / 欄定義清單常數參考。</returns>
    COMPAT_NODISCARD auto GetColumnDefinitions() const noexcept -> const std::vector<layout::ColumnDefinition>&;

    /// <summary>
    /// Sets Grid column definitions.
    /// 設定 Grid 欄定義清單。
    /// </summary>
    /// <param name="defs">Column definitions vector. / 欄定義清單。</param>
    auto SetColumnDefinitions(std::vector<layout::ColumnDefinition> defs) -> void;

    // --- Event & Data Bindings / 事件與資料綁定 (Bindings) ---

    /// <summary>
    /// Gets all event bindings on this node.
    /// 取得此節點之所有事件綁定。
    /// </summary>
    /// <returns>Const reference to event bindings. / 事件綁定清單常數參考。</returns>
    COMPAT_NODISCARD auto GetEventBindings() const noexcept -> const std::vector<EventBindingDescriptor>&;

    /// <summary>
    /// Adds or replaces an event binding by event name.
    /// 新增或更新事件綁定。
    /// </summary>
    /// <param name="binding">Event binding descriptor. / 事件綁定描述項。</param>
    auto AddEventBinding(EventBindingDescriptor binding) -> void;

    /// <summary>
    /// Removes an event binding by event name.
    /// 依事件名稱移除事件綁定。
    /// </summary>
    /// <param name="eventName">Event name. / 事件名稱。</param>
    /// <returns>True if removed. / 若成功移除則回傳 true。</returns>
    auto RemoveEventBinding(compat::string_view eventName) -> bool;

    /// <summary>
    /// Gets all MVVM data bindings on this node.
    /// 取得此節點之所有資料綁定。
    /// </summary>
    /// <returns>Const reference to data bindings. / 資料綁定清單常數參考。</returns>
    COMPAT_NODISCARD auto GetDataBindings() const noexcept -> const std::vector<DataBindingDescriptor>&;

    /// <summary>
    /// Adds or replaces a data binding by property name.
    /// 新增或更新資料綁定。
    /// </summary>
    /// <param name="binding">Data binding descriptor. / 資料綁定描述項。</param>
    auto AddDataBinding(DataBindingDescriptor binding) -> void;

    /// <summary>
    /// Removes a data binding by property name.
    /// 依屬性名稱移除資料綁定。
    /// </summary>
    /// <param name="propertyName">Property name. / 屬性名稱。</param>
    /// <returns>True if removed. / 若成功移除則回傳 true。</returns>
    auto RemoveDataBinding(compat::string_view propertyName) -> bool;

    // --- Search & Clone / 搜尋與複製 ---

    /// <summary>
    /// Recursively searches descendants by UUID.
    /// 遞迴依 UUID 搜尋子孫節點。
    /// </summary>
    /// <param name="uuid">Target UUID. / 目標 UUID。</param>
    /// <returns>Matching node pointer or nullptr. / 符合之節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByUuid(compat::string_view uuid) noexcept -> WidgetNode*;

    /// <summary>
    /// Recursively searches descendants by UUID (const).
    /// 遞迴依 UUID 唯讀搜尋子孫節點。
    /// </summary>
    /// <param name="uuid">Target UUID. / 目標 UUID。</param>
    /// <returns>Matching const node pointer or nullptr. / 符合之唯讀節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByUuid(compat::string_view uuid) const noexcept -> const WidgetNode*;

    /// <summary>
    /// Recursively searches descendants by identifier name.
    /// 遞迴依名稱搜尋子孫節點。
    /// </summary>
    /// <param name="name">Target identifier name. / 目標名稱。</param>
    /// <returns>Matching node pointer or nullptr. / 符合之節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByName(compat::string_view name) noexcept -> WidgetNode*;

    /// <summary>
    /// Recursively searches descendants by identifier name (const).
    /// 遞迴依名稱唯讀搜尋子孫節點。
    /// </summary>
    /// <param name="name">Target identifier name. / 目標名稱。</param>
    /// <returns>Matching const node pointer or nullptr. / 符合之唯讀節點指標或 nullptr。</returns>
    COMPAT_NODISCARD auto FindByName(compat::string_view name) const noexcept -> const WidgetNode*;

    /// <summary>
    /// Deep clones the entire subtree rooted at this node.
    /// 深層複製整棵節點子樹。
    /// </summary>
    /// <param name="generateNewUuids">If true, generates fresh UUIDs for cloned nodes; otherwise preserves original UUIDs. / 若為 true 則為所有新節點產生全新 UUID，否則完全保留原始 UUID。</param>
    /// <returns>Cloned subtree unique_ptr. / 複製後之子樹唯一指標。</returns>
    COMPAT_NODISCARD auto Clone(bool generateNewUuids = false) const -> std::unique_ptr<WidgetNode>;

private:
    struct Impl;
    compat::propagate_const<std::unique_ptr<Impl>> m_impl;
};

} // namespace designer
} // namespace cppui
