// filepath: include/ui/designer/metadata/PropertyValue.hpp
/**
 * @file PropertyValue.hpp
 * @brief Type-safe polymorphic property value variant wrapper and theme token reference.
 *        型別安全屬性值多型變體封裝 (PropertyValue) 與主題 Token 參照。
 */

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/core/Geometry.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/layout/LayoutTypes.hpp"
#include "ui/text/Font.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Brush descriptor kind enumeration.
/// 畫刷規格描述項型別。
/// </summary>
enum class BrushDescriptorType : std::uint8_t {
    Solid = 0,
    LinearGradient = 1
};

/// <summary>
/// Brush specification descriptor.
/// 畫刷規格描述項。
/// </summary>
struct BrushDescriptor {
    BrushDescriptorType type = BrushDescriptorType::Solid;
    core::Color color{ 0, 0, 0, 255 };
    core::Color gradientEndColor{ 0, 0, 0, 255 };
    core::Point startPoint{ 0.0f, 0.0f };
    core::Point endPoint{ 0.0f, 1.0f };

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other brush descriptor. / 另一個畫刷描述項。</param>
    /// <returns>True if all fields match. / 若所有欄位皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const BrushDescriptor& other) const noexcept -> bool {
        return type == other.type &&
               color == other.color &&
               gradientEndColor == other.gradientEndColor &&
               startPoint == other.startPoint &&
               endPoint == other.endPoint;
    }

    /// <summary>
    /// Inequality comparison operator.
    /// 不相等性比較運算子。
    /// </summary>
    /// <param name="other">Other brush descriptor. / 另一個畫刷描述項。</param>
    /// <returns>True if any field differs. / 若有任何欄位不同則回傳 true。</returns>
    COMPAT_NODISCARD auto operator!=(const BrushDescriptor& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// Theme token category enumeration.
/// 主題代幣分類列舉。
/// </summary>
enum class ThemeTokenType : std::uint8_t {
    Color = 0,
    Metric = 1,
    Typography = 2
};

/// <summary>
/// Theme token key reference allowing properties to reference theme tokens
/// for dynamic light/dark theme switching.
/// 主題代幣鍵值參照項 (ThemeTokenRef)。
/// 允許屬性值直接參照主題系統，支援動態深淺色切換。
/// </summary>
struct ThemeTokenRef {
    ThemeTokenType tokenType = ThemeTokenType::Color;
    std::string tokenName; // e.g. "accentPrimary", "controlBackground" / 例如 "accentPrimary", "controlBackground", "spacingMd"

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較運算子。
    /// </summary>
    /// <param name="other">Other theme token reference. / 另一個主題代幣參照項。</param>
    /// <returns>True if tokenType and tokenName match. / 若代幣型別與名稱皆相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const ThemeTokenRef& other) const noexcept -> bool {
        return tokenType == other.tokenType && tokenName == other.tokenName;
    }

    /// <summary>
    /// Inequality comparison operator.
    /// 不相等性比較運算子。
    /// </summary>
    /// <param name="other">Other theme token reference. / 另一個主題代幣參照項。</param>
    /// <returns>True if any field differs. / 若有任何欄位不同則回傳 true。</returns>
    COMPAT_NODISCARD auto operator!=(const ThemeTokenRef& other) const noexcept -> bool {
        return !(*this == other);
    }
};

/// <summary>
/// Type-safe polymorphic property value wrapper.
/// 型別安全屬性值多型變體封裝 (PropertyValue)。
/// </summary>
class CPPUI_API PropertyValue {
public:
    using VariantType = std::variant<
        std::monostate,
        bool,
        std::int32_t,
        std::int64_t,
        double,
        std::string,
        core::Point,
        core::Size,
        core::Rect,
        core::Thickness,
        layout::HorizontalAlignment,
        layout::VerticalAlignment,
        layout::Orientation,
        layout::Visibility,
        core::Color,
        BrushDescriptor,
        text::FontDescriptor,
        ThemeTokenRef
    >;

    PropertyValue() = default;

    PropertyValue(bool val) : m_value(val) {}
    PropertyValue(std::int32_t val) : m_value(val) {}
    PropertyValue(std::int64_t val) : m_value(val) {}
    PropertyValue(double val) : m_value(val) {}
    PropertyValue(float val) : m_value(static_cast<double>(val)) {}
    PropertyValue(const char* val) : m_value(std::string(val)) {}
    PropertyValue(std::string val) : m_value(std::move(val)) {}
    PropertyValue(compat::string_view val) : m_value(std::string(val)) {}
    PropertyValue(core::Point val) : m_value(val) {}
    PropertyValue(core::Size val) : m_value(val) {}
    PropertyValue(core::Rect val) : m_value(val) {}
    PropertyValue(core::Thickness val) : m_value(val) {}
    PropertyValue(layout::HorizontalAlignment val) : m_value(val) {}
    PropertyValue(layout::VerticalAlignment val) : m_value(val) {}
    PropertyValue(layout::Orientation val) : m_value(val) {}
    PropertyValue(layout::Visibility val) : m_value(val) {}
    PropertyValue(core::Color val) : m_value(val) {}
    PropertyValue(BrushDescriptor val) : m_value(val) {}
    PropertyValue(text::FontDescriptor val) : m_value(std::move(val)) {}
    PropertyValue(ThemeTokenRef val) : m_value(std::move(val)) {}

    /// <summary>
    /// Checks whether the underlying variant holds std::monostate.
    /// 判斷內部數值是否為空 (monostate)。
    /// </summary>
    /// <returns>True if empty. / 若為空則回傳 true。</returns>
    COMPAT_NODISCARD auto IsEmpty() const noexcept -> bool {
        return std::holds_alternative<std::monostate>(m_value);
    }

    /// <summary>
    /// Checks whether the stored value matches type T.
    /// 檢查目前持有型別是否符合 T。
    /// </summary>
    /// <typeparam name="T">Target alternative type. / 目標變體型別。</typeparam>
    /// <returns>True if holding T. / 若持有型別為 T 則回傳 true。</returns>
    template <typename T>
    COMPAT_NODISCARD auto Is() const noexcept -> bool {
        return std::holds_alternative<T>(m_value);
    }

    /// <summary>
    /// Safely extracts the stored value as T, returning TypeMismatch on mismatch.
    /// 安全取得內部數值，型別不符時回傳 TypeMismatch 錯誤。
    /// </summary>
    /// <typeparam name="T">Expected value type. / 預期之數值型別。</typeparam>
    /// <returns>Expected value of T or DesignerError. / T 之預期數值或錯誤。</returns>
    template <typename T>
    COMPAT_NODISCARD auto Get() const -> compat::expected<T, DesignerError> {
        if (const T* const val = std::get_if<T>(&m_value)) {
            return *val;
        }
        DesignerError err;
        err.code = DesignerErrorCode::TypeMismatch;
        err.message = "PropertyValue type mismatch during Get<T>()";
        return compat::unexpected(std::move(err));
    }

    /// <summary>
    /// Gets a const reference to the underlying std::variant.
    /// 取得直接變體參考。
    /// </summary>
    /// <returns>Const reference to VariantType. / VariantType 常數參考。</returns>
    COMPAT_NODISCARD auto GetVariant() const noexcept -> const VariantType& {
        return m_value;
    }

    /// <summary>
    /// Gets the canonical type name of the currently stored alternative.
    /// 取得目前持有的型別名稱。
    /// </summary>
    /// <returns>Type name string view. / 型別名稱字串視圖。</returns>
    COMPAT_NODISCARD auto GetTypeName() const noexcept -> compat::string_view;

    /// <summary>
    /// Converts the stored value to its canonical string representation.
    /// 轉換為標準字串表示式。
    /// </summary>
    /// <returns>Formatted string representation. / 格式化之字串表示。</returns>
    COMPAT_NODISCARD auto ToString() const -> std::string;

    /// <summary>
    /// Equality comparison operator.
    /// 相等性比較。
    /// </summary>
    /// <param name="other">Other PropertyValue. / 另一個屬性值。</param>
    /// <returns>True if underlying variants match. / 若底層變體相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator==(const PropertyValue& other) const noexcept -> bool {
        return m_value == other.m_value;
    }

    /// <summary>
    /// Inequality comparison operator.
    /// 不相等性比較。
    /// </summary>
    /// <param name="other">Other PropertyValue. / 另一個屬性值。</param>
    /// <returns>True if underlying variants differ. / 若底層變體不相等則回傳 true。</returns>
    COMPAT_NODISCARD auto operator!=(const PropertyValue& other) const noexcept -> bool {
        return !(*this == other);
    }

private:
    VariantType m_value;
};

} // namespace designer
} // namespace cppui
