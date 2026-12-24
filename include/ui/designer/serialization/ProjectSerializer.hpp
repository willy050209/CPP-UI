// filepath: include/ui/designer/serialization/ProjectSerializer.hpp
/**
 * @file ProjectSerializer.hpp
 * @brief Public interface for v2.0.0 multi-page ProjectDocument serialization
 *        with 100% backward-compatible loading of legacy v1.0.0 single-form .cppui.json files.
 *        多頁面 ProjectDocument v2.0.0 序列化公開介面，並 100% 向下相容載入 v1.0.0 單表單 .cppui.json。
 */

#pragma once

#include <memory>
#include <string>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"

namespace cppui {
namespace designer {

class ProjectDocument;

/// <summary>
/// Serializes and deserializes ProjectDocument containers using .cppui.json schema v2.0.0,
/// transparently upgrading legacy v1.0.0 single-form documents on load.
/// 多頁面專案序列化器，輸出 schema v2.0.0 並於載入時自動向下相容升級 v1.0.0 單表單。
/// </summary>
class CPPUI_API ProjectSerializer {
public:
    /// <summary>
    /// Serializes a ProjectDocument into deterministic v2.0.0 JSON.
    /// 將 ProjectDocument 序列化為確定性 v2.0.0 JSON 字串。
    /// </summary>
    /// <param name="project">Project document reference. / 專案文件參考。</param>
    /// <returns>Serialized JSON string or DesignerError. / 序列化字串或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto Serialize(
        const ProjectDocument& project
    ) -> compat::expected<std::string, DesignerError>;

    /// <summary>
    /// Deserializes either a v2.0.0 multi-page project or a legacy v1.0.0 single-form JSON
    /// into a ProjectDocument.
    /// 反序列化 v2.0.0 多頁面專案或 v1.0.0 單表單 .cppui.json 為 ProjectDocument。
    /// </summary>
    /// <param name="jsonText">Raw .cppui.json text. / JSON 原始文字。</param>
    /// <returns>ProjectDocument unique_ptr or structured DesignerError. / 還原之專案文件或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto Deserialize(
        compat::string_view jsonText
    ) -> compat::expected<std::unique_ptr<ProjectDocument>, DesignerError>;
};

} // namespace designer
} // namespace cppui
