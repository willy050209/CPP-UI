// filepath: include/ui/designer/metadata/PropertyDescriptor.hpp
/**
 * @file PropertyDescriptor.hpp
 * @brief Control property metadata descriptor and global metadata registry.
 *        控制項屬性元資料描述項 (PropertyDescriptor) 與全域屬性註冊表。
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Property category enumeration for grouping and filtering in the Inspector panel.
/// 屬性分類目錄列舉 (供 Inspector 屬性編輯面板分組與篩選)。
/// </summary>
enum class PropertyCategory : std::uint8_t {
    Common = 0,     // Common basic properties (Name, IsEnabled, Visibility) / 常用基礎屬性
    Layout = 1,     // Layout properties (Width, Height, Margin, HorizontalAlignment) / 佈局排版屬性
    Appearance = 2, // Visual appearance properties (Background, BorderBrush, Opacity) / 視覺外觀屬性
    Text = 3,       // Typography properties (Text, FontSize, FontFamily, FontWeight) / 文字排版屬性
    Behavior = 4    // Behavioral properties (IsChecked, Minimum, Maximum, Value) / 行為屬性
};

/// <summary>
/// Control property metadata descriptor encapsulating name, default value, category, and read-only flag.
/// 屬性元資料描述項 (PropertyDescriptor)，封裝屬性名稱、預設值、所屬分類與唯讀標記。
/// </summary>
struct PropertyDescriptor {
    std::string name;
    PropertyValue defaultValue;
    PropertyCategory category = PropertyCategory::Common;
    bool isReadOnly = false;

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other descriptor. / 另一個描述項。</param>
    /// <returns>True if all fields match. / 若所有欄位皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const PropertyDescriptor& other) const noexcept -> bool {
        return name == other.name && defaultValue == other.defaultValue &&
               category == other.category && isReadOnly == other.isReadOnly;
    }
};

/// <summary>
/// Global control property metadata registry providing descriptor queries and default-value comparisons per NodeType.
/// 全域控制項屬性元資料註冊表 (PropertyMetadataRegistry)，提供針對各 NodeType 的標準屬性查詢與預設值比對。
/// </summary>
class CPPUI_API PropertyMetadataRegistry {
public:
    /// <summary>
    /// Gets all property descriptors registered for the specified control type.
    /// 取得指定控制項型別之所有屬性描述項清單。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <returns>Const reference to descriptor list. / 屬性描述項清單。</returns>
    COMPAT_NODISCARD static auto GetDescriptors(NodeType type) -> const std::vector<PropertyDescriptor>&;

    /// <summary>
    /// Queries the default value for a specific property on a control type.
    /// 查詢指定控制項屬性之預設值。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <returns>Default value if registered, or nullopt. / 若屬性存在回傳預設值，否則回傳 nullopt。</returns>
    COMPAT_NODISCARD static auto GetDefaultValue(NodeType type, compat::string_view propName) -> compat::optional<PropertyValue>;

    /// <summary>
    /// Checks whether a value equals the property's default value (for default value elision during serialization).
    /// 檢查某數值是否等於該屬性之預設值 (用於序列化時之 Default Value Elision)。
    /// </summary>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <param name="propName">Property name. / 屬性名稱。</param>
    /// <param name="value">Value to compare. / 欲比對之數值。</param>
    /// <returns>True if equal to default value. / 若相等回傳 true。</returns>
    COMPAT_NODISCARD static auto IsDefaultValue(NodeType type, compat::string_view propName, const PropertyValue& value) -> bool;
};

} // namespace designer
} // namespace cppui
