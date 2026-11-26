// filepath: include/ui/designer/metadata/AttachedProperties.hpp
/**
 * @file AttachedProperties.hpp
 * @brief Standard attached property constants and static validators (Grid/Canvas/ToolTip).
 *        附加屬性 (Attached Properties) 描述符與標準定義常數 (Grid/Canvas/ToolTip)。
 */

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/metadata/PropertyValue.hpp"

namespace cppui {
namespace designer {

/// <summary>
/// Standard attached property name constants and static validation helpers.
/// 標準附加屬性常數名稱與靜態輔助驗證器。
/// </summary>
class CPPUI_API AttachedProperties {
public:
    COMPAT_INLINE_VAR static constexpr const char* GridRow = "Grid.Row";
    COMPAT_INLINE_VAR static constexpr const char* GridColumn = "Grid.Column";
    COMPAT_INLINE_VAR static constexpr const char* GridRowSpan = "Grid.RowSpan";
    COMPAT_INLINE_VAR static constexpr const char* GridColumnSpan = "Grid.ColumnSpan";
    COMPAT_INLINE_VAR static constexpr const char* CanvasLeft = "Canvas.Left";
    COMPAT_INLINE_VAR static constexpr const char* CanvasTop = "Canvas.Top";
    COMPAT_INLINE_VAR static constexpr const char* ToolTipText = "ToolTip.Text";

    /// <summary>
    /// Validates an attached property value against its expected type and domain bounds.
    /// 驗證附加屬性數值合法性。
    /// </summary>
    /// <param name="propName">Attached property name. / 附加屬性名稱。</param>
    /// <param name="val">Candidate property value. / 傳入數值。</param>
    /// <returns>Void if valid, otherwise a structured DesignerError. / 若合法回傳 void，否則回傳錯誤代碼。</returns>
    COMPAT_NODISCARD static auto Validate(
        compat::string_view propName,
        const PropertyValue& val
    ) -> compat::expected<void, DesignerError> {
        if (propName == GridRow || propName == GridColumn) {
            const auto res = val.Get<std::int32_t>();
            if (!res.has_value() || res.value() < 0) {
                DesignerError err;
                err.code = DesignerErrorCode::TypeMismatch;
                err.message = std::string(propName) + " must be a non-negative int32_t";
                return compat::unexpected(std::move(err));
            }
            return {};
        }
        if (propName == GridRowSpan || propName == GridColumnSpan) {
            const auto res = val.Get<std::int32_t>();
            if (!res.has_value() || res.value() < 1) {
                DesignerError err;
                err.code = DesignerErrorCode::TypeMismatch;
                err.message = std::string(propName) + " must be a positive int32_t (>= 1)";
                return compat::unexpected(std::move(err));
            }
            return {};
        }
        if (propName == CanvasLeft || propName == CanvasTop) {
            const auto res = val.Get<double>();
            if (!res.has_value()) {
                DesignerError err;
                err.code = DesignerErrorCode::TypeMismatch;
                err.message = std::string(propName) + " must be a double";
                return compat::unexpected(std::move(err));
            }
            return {};
        }
        if (propName == ToolTipText) {
            const auto res = val.Get<std::string>();
            if (!res.has_value()) {
                DesignerError err;
                err.code = DesignerErrorCode::TypeMismatch;
                err.message = std::string(propName) + " must be a string";
                return compat::unexpected(std::move(err));
            }
            return {};
        }
        return {};
    }
};

} // namespace designer
} // namespace cppui
