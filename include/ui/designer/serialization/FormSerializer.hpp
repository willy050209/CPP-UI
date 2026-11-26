// filepath: include/ui/designer/serialization/FormSerializer.hpp
/**
 * @file FormSerializer.hpp
 * @brief Public interface for lossless form document JSON serialization and fault-tolerant deserialization.
 *        表單文件無損 JSON 序列化與容錯反序列化公開介面。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {

class FormDocumentNode;

/// <summary>
/// Lossless form document JSON serializer and deserializer.
/// Follows deterministic key ordering, default value elision, and structured error reporting for .cppui.json.
/// 表單文件無損序列化與反序列化器 (FormSerializer)。
/// 遵循 .cppui.json 確定性鍵值排序、預設值剔除與結構化錯誤回報規範。
/// </summary>
class CPPUI_API FormSerializer {
public:
    /// <summary>
    /// Serializes a form document AST into a Git-friendly deterministic JSON string
    /// with automatic default value elision.
    /// 將表單文件 AST 序列化為 Git 友善的確定性 JSON 字串。
    /// 自動執行預設值剔除 (Default Value Elision)，大幅精簡輸出檔案。
    /// </summary>
    /// <param name="doc">Form document root node. / 表單文件根節點。</param>
    /// <returns>Serialized JSON string or structured DesignerError. / 序列化成功之 JSON 字串，或結構化錯誤資訊。</returns>
    COMPAT_NODISCARD static auto Serialize(
        const FormDocumentNode& doc
    ) -> compat::expected<std::string, DesignerError>;

    /// <summary>
    /// Deserializes a JSON string into a complete FormDocumentNode hierarchy.
    /// Fault-tolerant: malformed input safely returns an error carrying a JSON Pointer without crashing.
    /// 從 JSON 字串反序列化重建完整的 FormDocumentNode 階層樹。
    /// 具備嚴格容錯機制，輸入損毀時安全回傳帶有 JSON Pointer 的錯誤代碼，絕不崩潰。
    /// </summary>
    /// <param name="jsonText">Raw .cppui.json text content. / .cppui.json 內容文字。</param>
    /// <returns>Constructed FormDocumentNode unique_ptr or structured DesignerError. / 反序列化建立之 FormDocumentNode 指標，或結構化錯誤資訊。</returns>
    COMPAT_NODISCARD static auto Deserialize(
        compat::string_view jsonText
    ) -> compat::expected<std::unique_ptr<FormDocumentNode>, DesignerError>;
};

} // namespace designer
} // namespace cppui
