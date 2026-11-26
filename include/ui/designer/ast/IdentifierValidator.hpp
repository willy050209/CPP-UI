// filepath: include/ui/designer/ast/IdentifierValidator.hpp
/**
 * @file IdentifierValidator.hpp
 * @brief Validator for C++ member identifier syntax, reserved keyword collisions,
 *        framework member collisions, and document-wide uniqueness.
 *        C++ 成員變數名稱語法合法性、關鍵字衝突與全域消歧義檢驗器。
 */

#pragma once

#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {

class FormDocumentNode;

/// <summary>
/// C++ identifier syntax and collision validator.
/// C++ 變數識別字語法與碰撞檢驗器 (IdentifierValidator)。
/// </summary>
class CPPUI_API IdentifierValidator {
public:
    /// <summary>
    /// Validates whether a variable name is a legal C++ identifier and does not collide
    /// with C++ keywords or framework reserved members.
    /// 檢查變數名稱是否符合合法 C++ 識別字語法，且未與關鍵字或框架保留字衝突。
    /// </summary>
    /// <param name="name">Candidate identifier name. / 待驗證名稱。</param>
    /// <returns>Void if valid, otherwise a structured DesignerError. / 若合法回傳 void，否則回傳錯誤代碼。</returns>
    COMPAT_NODISCARD static auto ValidateIdentifier(
        compat::string_view name
    ) -> compat::expected<void, DesignerError>;

    /// <summary>
    /// Checks whether a variable name is globally unique within the target form document.
    /// 判斷名稱是否在目標表單文件中具備全域唯一性。
    /// </summary>
    /// <param name="doc">Target form document node. / 表單文件根節點。</param>
    /// <param name="name">Candidate variable name. / 變數名稱。</param>
    /// <param name="excludeUuid">Optional node UUID to exclude from comparison (for self-rename). / 欲排除比對之節點 UUID (用於節點自身重新命名)。</param>
    /// <returns>True if globally unique. / 若全域唯一傳回 true。</returns>
    COMPAT_NODISCARD static auto IsUniqueInDocument(
        const FormDocumentNode& doc,
        compat::string_view name,
        compat::string_view excludeUuid = ""
    ) noexcept -> bool;

    /// <summary>
    /// Generates a globally unique sequential name based on node type (e.g., button1, button2, grid1).
    /// 依節點型別自動遞增生成全域唯一名稱 (例如 button1, button2, grid1)。
    /// </summary>
    /// <param name="doc">Target form document node. / 表單文件根節點。</param>
    /// <param name="type">Node type. / 節點型別。</param>
    /// <returns>Unique variable name. / 全域唯一變數名稱。</returns>
    COMPAT_NODISCARD static auto GenerateUniqueName(
        const FormDocumentNode& doc,
        NodeType type
    ) -> std::string;
};

} // namespace designer
} // namespace cppui
