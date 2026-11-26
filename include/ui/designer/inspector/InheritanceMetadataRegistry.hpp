// filepath: include/ui/designer/inspector/InheritanceMetadataRegistry.hpp
/**
 * @file InheritanceMetadataRegistry.hpp
 * @brief Static inheritance-chain property and event metadata registry for CPPUI Designer.
 *        靜態繼承鏈屬性與事件元資料註冊表 (InheritanceMetadataRegistry)。
 */

#pragma once

#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/metadata/PropertyDescriptor.hpp"
#include "ui/designer/inspector/InspectorTypes.hpp"

namespace cppui {
namespace designer {
namespace inspector {

/// <summary>
/// Static registry aggregating properties and events along the control inheritance hierarchy
/// (Visual -> UIElement -> Control -> ContentControl -> concrete controls), with multi-selection
/// intersection, context-aware attached properties, and handler auto-naming.
/// 靜態繼承鏈屬性與事件元資料註冊表 (InheritanceMetadataRegistry)，模擬控制項繼承體系，
/// 提供完整的屬性/事件聚合查詢、多選交集計算、動態情境感知附加屬性解析與預設處理常式自動命名。
/// </summary>
class CPPUI_API InheritanceMetadataRegistry {
public:
    /// <summary>
    /// Returns all public property descriptors aggregated along the inheritance chain for a node type.
    /// 取得指定節點型別沿繼承鏈聚合的所有公開屬性描述項清單。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <returns>Const reference to property descriptor vector. / 完整屬性描述項清單。</returns>
    COMPAT_NODISCARD static auto GetDescriptorsForType(NodeType type) -> const std::vector<PropertyDescriptor>&;

    /// <summary>
    /// Returns all supported routed event and command descriptors for a node type.
    /// 取得指定節點型別所支援的所有路由事件與 Command 描述項清單。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <returns>Const reference to event descriptor vector. / 事件描述項清單。</returns>
    COMPAT_NODISCARD static auto GetEventDescriptorsForType(NodeType type) -> const std::vector<EventDescriptor>&;

    /// <summary>
    /// Computes the intersection of properties shared across multiple selected node types.
    /// 計算多個節點型別共同擁有的屬性交集 (Multi-Selection Property Intersection)。
    /// </summary>
    /// <param name="types">List of selected node types. / 選取的節點型別清單。</param>
    /// <returns>Intersected property descriptors preserving inheritance order. / 交集屬性描述項清單，順序依繼承鏈層級與分類穩定排列。</returns>
    COMPAT_NODISCARD static auto ComputePropertyIntersection(
        const std::vector<NodeType>& types
    ) -> std::vector<PropertyDescriptor>;

    /// <summary>
    /// Computes the intersection of events shared across multiple selected node types.
    /// 計算多個節點型別共同擁有的事件交集 (Multi-Selection Event Intersection)。
    /// </summary>
    /// <param name="types">List of selected node types. / 選取的節點型別清單。</param>
    /// <returns>Intersected event descriptors. / 交集事件描述項清單。</returns>
    COMPAT_NODISCARD static auto ComputeEventIntersection(
        const std::vector<NodeType>& types
    ) -> std::vector<EventDescriptor>;

    /// <summary>
    /// Returns context-aware attached properties dictated by the parent container type.
    /// 依據父容器節點型別取得動態掛載的附加屬性描述項清單。
    /// </summary>
    /// <param name="parentType">Parent container type, or nullopt if none/mixed. / 父容器節點型別（可為 nullopt 表示無父容器或非特定佈局）。</param>
    /// <returns>Attached property descriptors to display. / 應動態呈現之附加屬性描述項清單。</returns>
    COMPAT_NODISCARD static auto GetAttachedPropertiesForParent(
        compat::optional<NodeType> parentType
    ) -> std::vector<PropertyDescriptor>;

    /// <summary>
    /// Generates a standard event handler name from widget name and event name (e.g., "OnSubmitBtnClick").
    /// 根據控制項變數名稱與事件名稱自動生成標準風格之事件處理常式名稱（例如 "OnSubmitBtnClick"）。
    /// </summary>
    /// <param name="nodeName">Control variable name (e.g. "submitBtn"). / 控制項變數名稱。</param>
    /// <param name="eventName">Event name (e.g. "Click"). / 事件名稱。</param>
    /// <returns>Suggested handler name. / 建議之事件處理常式名稱。</returns>
    COMPAT_NODISCARD static auto GenerateDefaultHandlerName(
        compat::string_view nodeName,
        compat::string_view eventName
    ) -> std::string;

    /// <summary>
    /// Returns the friendly type name of a PropertyValue (e.g. "double", "string", "Thickness", "Color").
    /// 取得屬性型別的標準友好名稱（例如 "double", "string", "Thickness", "Color"）。
    /// </summary>
    /// <param name="val">Sample property value. / 樣品屬性值。</param>
    /// <returns>Friendly type name string. / 型別名稱字串。</returns>
    COMPAT_NODISCARD static auto GetFriendlyTypeName(const PropertyValue& val) -> std::string;

    /// <summary>
    /// Queries available enum option strings for a property name.
    /// 查詢列舉屬性之所有可用選項字串清單。
    /// </summary>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <returns>Option strings, or empty if not an enum property. / 選項清單，若非已知列舉屬性則回傳空清單。</returns>
    COMPAT_NODISCARD static auto GetEnumOptions(compat::string_view propName) -> std::vector<std::string>;

    /// <summary>
    /// Queries suggested theme token identifiers for a property name.
    /// 查詢特定分類的主題 Token 建議識別名稱清單。
    /// </summary>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <returns>Suggested theme token names. / 建議之主題 Token 清單。</returns>
    COMPAT_NODISCARD static auto GetThemeTokenSuggestions(compat::string_view propName) -> std::vector<std::string>;
};

} // namespace inspector
} // namespace designer
} // namespace cppui
