// filepath: src/designer/serialization/ProjectSerializer.cpp
/**
 * @file ProjectSerializer.cpp
 * @brief Implements deterministic v2.0.0 ProjectDocument JSON serialization and
 *        100% backward-compatible v1.0.0 single-form deserialization.
 *        實作多頁面專案 v2.0.0 JSON 序列化與 v1.0.0 向下相容載入。
 */

#include "ui/designer/serialization/ProjectSerializer.hpp"
#include "designer/serialization/JsonParserInternal.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/ast/ProjectDocument.hpp"
#include "ui/designer/serialization/FormSerializer.hpp"
#include "ui/designer/serialization/SchemaVersion.hpp"
#include <cstddef>
#include <string>
#include <utility>

namespace cppui {
namespace designer {

auto ProjectSerializer::Serialize(
    const ProjectDocument& project
) -> compat::expected<std::string, DesignerError> {
    detail::JsonValue::ObjectType rootObj;
    rootObj["schemaVersion"] = detail::JsonValue(ProjectSchemaVersion);
    rootObj["projectName"] = detail::JsonValue(std::string(project.GetProjectName()));
    rootObj["defaultNamespace"] = detail::JsonValue(std::string(project.GetDefaultNamespace()));
    rootObj["startupDocumentId"] = detail::JsonValue(std::string(project.GetStartupDocumentId()));
    rootObj["activeDocumentId"] = detail::JsonValue(std::string(project.GetActiveDocumentId()));

    detail::JsonValue::ArrayType docsArr;
    for (std::size_t i = 0U; i < project.GetDocumentCount(); ++i) {
        const FormDocumentNode& doc = *project.GetDocument(i);
        const auto parsedRes = FormSerializer::Serialize(doc).and_then(
            [](const std::string& json) -> compat::expected<detail::JsonValue, DesignerError> {
                return detail::JsonValue::Parse(json);
            }
        );
        if (!parsedRes.has_value()) {
            return compat::unexpected(parsedRes.error());
        }
        auto obj = parsedRes->AsObject();
        obj["documentId"] = detail::JsonValue(doc.GetDocumentId());
        docsArr.push_back(detail::JsonValue(std::move(obj)));
    }
    rootObj["documents"] = detail::JsonValue(std::move(docsArr));

    const detail::JsonValue rootVal(std::move(rootObj));
    return rootVal.ToString(0);
}

auto ProjectSerializer::Deserialize(
    const compat::string_view jsonText
) -> compat::expected<std::unique_ptr<ProjectDocument>, DesignerError> {
    const auto parsedRes = detail::JsonValue::Parse(jsonText);
    if (!parsedRes.has_value()) {
        return compat::unexpected(parsedRes.error());
    }
    const detail::JsonValue& rootVal = *parsedRes;
    if (!rootVal.IsObject()) {
        DesignerError err;
        err.code = DesignerErrorCode::InvalidJson;
        err.message = "Project JSON root must be an object";
        err.jsonPointer = "/";
        return compat::unexpected(std::move(err));
    }

    const auto* const verVal = rootVal.Find("schemaVersion");
    if (!verVal || !verVal->IsString()) {
        DesignerError err;
        err.code = DesignerErrorCode::SchemaMismatch;
        err.message = "Missing or invalid schemaVersion";
        err.jsonPointer = "/schemaVersion";
        return compat::unexpected(std::move(err));
    }

    // Check for v2.0.0 multi-document format / 偵測 v2.0.0 多文件格式
    if (const auto* const docsVal = rootVal.Find("documents")) {
        if (!docsVal->IsArray() || docsVal->AsArray().empty()) {
            DesignerError err;
            err.code = DesignerErrorCode::SchemaMismatch;
            err.message = "v2.0.0 project 'documents' must be a non-empty array";
            err.jsonPointer = "/documents";
            return compat::unexpected(std::move(err));
        }

        const std::string projName = rootVal.Find("projectName")
            ? rootVal.Find("projectName")->AsString()
            : "MyCppUIApp";
        const std::string defaultNs = rootVal.Find("defaultNamespace")
            ? rootVal.Find("defaultNamespace")->AsString()
            : "MyApp";
        auto project = std::make_unique<ProjectDocument>(projName, defaultNs);

        const auto& arr = docsVal->AsArray();
        for (std::size_t i = 0U; i < arr.size(); ++i) {
            const std::string docJson = arr[i].ToString(0);
            auto docRes = FormSerializer::Deserialize(docJson);
            if (!docRes.has_value()) {
                DesignerError err = docRes.error();
                err.jsonPointer = "/documents/" + std::to_string(i) + err.jsonPointer;
                return compat::unexpected(std::move(err));
            }
            const auto addRes = project->AddDocument(std::move(*docRes));
            if (!addRes.has_value()) {
                DesignerError err = addRes.error();
                err.jsonPointer = "/documents/" + std::to_string(i);
                return compat::unexpected(std::move(err));
            }
        }

        if (const auto* const startupVal = rootVal.Find("startupDocumentId"); startupVal && startupVal->IsString()) {
            (void)project->SetStartupDocument(startupVal->AsString());
        }
        if (const auto* const activeVal = rootVal.Find("activeDocumentId"); activeVal && activeVal->IsString()) {
            (void)project->SetActiveDocument(activeVal->AsString());
        }
        return project;
    }

    // Legacy v1.0.0 single-form fallback / 向下相容載入 v1.0.0 單表單 .cppui.json
    auto singleRes = FormSerializer::Deserialize(jsonText);
    if (!singleRes.has_value()) {
        return compat::unexpected(singleRes.error());
    }
    const std::string ns = (*singleRes)->GetSettings().targetNamespace;
    const std::string name = (*singleRes)->GetSettings().className + "App";
    auto project = std::make_unique<ProjectDocument>(name, ns);
    const auto addRes = project->AddDocument(std::move(*singleRes));
    if (!addRes.has_value()) {
        return compat::unexpected(addRes.error());
    }
    return project;
}

} // namespace designer
} // namespace cppui
