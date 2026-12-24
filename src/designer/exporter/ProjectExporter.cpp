// filepath: src/designer/exporter/ProjectExporter.cpp
/**
 * @file ProjectExporter.cpp
 * @brief Implementation of the standalone CMake project exporter and incremental user source code merger.
 *        CPPUI Designer 完整 CMake 專案匯出引擎實作。
 */

#include "ui/designer/exporter/ProjectExporter.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/codegen/CMakeSnippetEmitter.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/codegen/FormCodegenPipeline.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/serialization/FormSerializer.hpp"
#include "compat/Compat.hpp"
#include "ui/designer/serialization/ProjectSerializer.hpp"
#include "compat/Compat.hpp"
#include <cstddef>
#include <fstream>
#include <map>
#include <sstream>
#include <utility>

namespace cppui {
namespace designer {
namespace exporter {

namespace {

auto WriteFileContent(const compat::filesystem::path& path, const compat::string_view content) -> bool {
    std::ofstream file(path.string(), std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    return file.good();
}

static auto ReadFileContent(const compat::filesystem::path& path) -> compat::optional<std::string> {
    std::ifstream file(path.string(), std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return compat::nullopt;
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

static auto IsLegacyBrokenCMakeLists(const compat::string_view content) -> bool {
    const bool missingMinRequired = (content.find("cmake_minimum_required") == compat::string_view::npos);
    const bool usesLegacyCppuiTarget =
        content.find("PRIVATE cppui)") != compat::string_view::npos &&
        content.find("CppUI::CppUI") == compat::string_view::npos &&
        content.find("FetchContent") == compat::string_view::npos;
    return missingMinRequired || usesLegacyCppuiTarget;
}

static auto IsLegacyBrokenMainCpp(const compat::string_view content) -> bool {
    return content.find("cppui::app::Application app;") != compat::string_view::npos &&
           content.find("app.Run(") != compat::string_view::npos;
}

static auto ExportPictureBoxAssetsTailRec(
    WidgetNode* const node,
    const compat::filesystem::path& assetsDir,
    std::map<std::string, std::string>& copiedMap,
    std::vector<std::string>& outGeneratedFiles
) -> void {
    if (!node) {
        return;
    }

    if (node->GetType() == NodeType::PictureBox) {
        if (const auto srcProp = node->GetProperty("Source");
            srcProp.has_value() && srcProp->Is<std::string>()) {
            const std::string rawSrc = srcProp->Get<std::string>().value();
            if (!rawSrc.empty()) {
                std::error_code ec;
                const compat::filesystem::path srcPath(rawSrc);
                if (compat::filesystem::exists(srcPath, ec) && compat::filesystem::is_regular_file(srcPath, ec)) {
                    std::error_code canonEc;
                    const compat::filesystem::path canonPath = compat::filesystem::canonical(srcPath, canonEc);
                    const std::string canonicalKey = canonEc ? srcPath.lexically_normal().string() : canonPath.string();
                    const std::string lookupKey = canonicalKey.empty() ? rawSrc : canonicalKey;

                    auto it = copiedMap.find(lookupKey);
                    std::string assetRelPath;
                    if (it != copiedMap.end()) {
                        assetRelPath = it->second;
                    } else {
                        const std::string stem = srcPath.stem().string();
                        const std::string ext = srcPath.extension().string();
                        std::string candidateName = srcPath.filename().string();
                        std::size_t suffix = 1;
                        while (compat::filesystem::exists(assetsDir / candidateName, ec)) {
                            // Avoid overwriting a distinct previously copied asset with the same filename
                            // 避免不同路徑的同名圖片互相覆蓋
                            bool usedByAnother = false;
                            for (const auto& kv : copiedMap) {
                                if (kv.second == ("assets/" + candidateName)) {
                                    usedByAnother = true;
                                    break;
                                }
                            }
                            if (!usedByAnother) {
                                break;
                            }
                            candidateName = stem + "_" + std::to_string(suffix++) + ext;
                        }

                        const auto destPath = assetsDir / candidateName;
                        if (compat::filesystem::copy_file(
                                srcPath,
                                destPath,
                                compat::filesystem::copy_options::overwrite_existing,
                                ec)) {
                            assetRelPath = "assets/" + candidateName;
                            copiedMap[lookupKey] = assetRelPath;
                            outGeneratedFiles.push_back(destPath.string());
                        }
                    }

                    if (!assetRelPath.empty()) {
                        node->SetProperty("Source", PropertyValue(assetRelPath));
                    }
                }
            }
        }
    }

    for (std::size_t i = 0; i < node->GetChildCount(); ++i) {
        ExportPictureBoxAssetsTailRec(node->GetChild(i), assetsDir, copiedMap, outGeneratedFiles);
    }
}

} // anonymous namespace

auto ProjectExporter::MergeUserSource(
    const compat::string_view existingSource,
    const compat::string_view newGeneratedSource,
    const compat::string_view className
) -> std::string {
    const std::string existing(existingSource);
    const std::string generated(newGeneratedSource);
    const std::string classPrefix = std::string(className) + "::";

    // Locate all function stubs in the newly generated source (e.g. void MainForm::OnSubmitClicked(...) { ... })
    // 尋找新生成代碼中的所有函式 Stub
    std::size_t searchPos = 0;
    std::vector<std::string> newStubs;

    while (true) {
        const std::size_t funcPos = generated.find(classPrefix, searchPos);
        if (funcPos == std::string::npos) {
            break;
        }

        // Backtrack to start of return type line
        // 往回找函式回傳型別開頭
        std::size_t lineStart = generated.rfind('\n', funcPos);
        lineStart = (lineStart == std::string::npos) ? 0 : lineStart + 1;

        // Extract method identifier
        // 取得函式名稱
        const std::size_t nameStart = funcPos + classPrefix.length();
        const std::size_t parenPos = generated.find('(', nameStart);
        if (parenPos == std::string::npos) {
            searchPos = funcPos + classPrefix.length();
            continue;
        }

        const std::string funcName = generated.substr(nameStart, parenPos - nameStart);

        // Skip constructor stub
        // 建構子特殊處理（若為建構子直接略過）
        if (funcName == className) {
            searchPos = parenPos + 1;
            continue;
        }

        // Locate function body closing brace '}'
        // 尋找函式結束的大括號 '}'
        const std::size_t braceStart = generated.find('{', parenPos);
        if (braceStart == std::string::npos) {
            searchPos = parenPos + 1;
            continue;
        }

        const std::size_t braceEnd = generated.find('}', braceStart);
        if (braceEnd == std::string::npos) {
            searchPos = braceStart + 1;
            continue;
        }

        const std::size_t funcEnd = braceEnd + 1;
        const std::string fullStub = generated.substr(lineStart, funcEnd - lineStart);

        // Check if existing source already defines this handler
        // 檢查既有原始碼中是否已存在此函式名稱
        const std::string needle = classPrefix + funcName + "(";
        if (existing.find(needle) == std::string::npos) {
            newStubs.push_back(fullStub);
        }

        searchPos = funcEnd;
    }

    if (newStubs.empty()) {
        return existing;
    }

    // Insert new stubs right before the last closing namespace brace, or append at EOF
    // 將新 Stubs 附加至既有檔案最後一個 namespace 結束括弧前，或直接附加於末尾
    std::string merged = existing;
    std::size_t lastNamespaceEnd = merged.rfind("} // namespace");
    if (lastNamespaceEnd == std::string::npos) {
        lastNamespaceEnd = merged.rfind('}');
    }

    std::ostringstream appendBlock;
    appendBlock << "\n\n// --- Automatically Appended Event Handler Stubs by CPPUI Designer ---\n";
    for (const auto& stub : newStubs) {
        appendBlock << "\n" << stub << "\n";
    }

    if (lastNamespaceEnd != std::string::npos) {
        merged.insert(lastNamespaceEnd, appendBlock.str() + "\n");
    } else {
        merged.append(appendBlock.str());
    }

    return merged;
}

auto ProjectExporter::ExportProject(
    const FormDocumentNode& doc,
    const ProjectExportOptions& options
) -> ExportResult {
    ExportResult res;
    const compat::filesystem::path root(options.outputDirectory);

    std::error_code ec;
    compat::filesystem::create_directories(root / "include" / options.targetNamespace, ec);
    compat::filesystem::create_directories(root / "src", ec);
    compat::filesystem::create_directories(root / "assets", ec);

    if (ec) {
        res.success = false;
        res.errorMessage = "Failed to create project directories: " + ec.message();
        return res;
    }

    // Clone AST for export and copy PictureBox local image assets into assets/
    // 複製 AST 供匯出並將 PictureBox 本機圖片複製至 assets/ 目錄並改寫相對路徑
    FormDocumentNode exportDoc(doc.GetSettings());
    if (doc.GetRoot()) {
        auto clonedRoot = doc.GetRoot()->Clone(false);
        std::map<std::string, std::string> copiedAssets;
        ExportPictureBoxAssetsTailRec(clonedRoot.get(), root / "assets", copiedAssets, res.generatedFiles);
        exportDoc.SetRoot(std::move(clonedRoot));
    }

    // Execute code generation pipeline / 執行代碼生成
    codegen::FormCodegenPipeline pipeline;
    codegen::CodegenOptions codegenOpts;
    codegenOpts.rootNamespace = options.targetNamespace;
    codegenOpts.formClassName = options.formClassName;
    codegenOpts.projectName = options.projectName;

    const auto codegenRes = pipeline.Generate(exportDoc, codegenOpts);
    if (!codegenRes.has_value()) {
        res.success = false;
        res.errorMessage = codegenRes.error().message;
        return res;
    }

    const auto& cr = *codegenRes;

    // 1. Generate or repair CMakeLists.txt / 生成或修復 CMakeLists.txt
    if (options.generateCMakeLists) {
        const auto cmakePath = root / "CMakeLists.txt";
        const bool exists = compat::filesystem::exists(cmakePath);
        if (!exists) {
            WriteFileContent(cmakePath, cr.cmakeSnippet);
            res.generatedFiles.push_back(cmakePath.string());
        } else {
            const auto existingCMake = ReadFileContent(cmakePath);
            const bool shouldRepair = options.overwriteBuildFiles ||
                (existingCMake.has_value() && IsLegacyBrokenCMakeLists(*existingCMake));
            if (shouldRepair && (!existingCMake.has_value() || *existingCMake != cr.cmakeSnippet)) {
                WriteFileContent(cmakePath, cr.cmakeSnippet);
                res.updatedFiles.push_back(cmakePath.string());
            }
        }
    }

    // 2. Generate .gitignore / 生成 .gitignore
    if (options.generateGitignore) {
        const auto gitignorePath = root / ".gitignore";
        if (!compat::filesystem::exists(gitignorePath)) {
            constexpr const char* gitignoreContent =
                "build/\n"
                "out/\n"
                "bin/\n"
                "*.obj\n"
                "*.o\n"
                "*.exe\n"
                "*.pdb\n"
                "*.lib\n"
                "*.a\n"
                ".vs/\n"
                ".vscode/\n";
            WriteFileContent(gitignorePath, gitignoreContent);
            res.generatedFiles.push_back(gitignorePath.string());
        }
    }

    // 3. Always regenerate <FormClass>.designer.hpp / 全量覆寫更新 <FormClass>.designer.hpp
    const auto designerHppPath = root / "include" / options.targetNamespace / (options.formClassName + ".designer.hpp");
    WriteFileContent(designerHppPath, cr.designerHeader);
    res.generatedFiles.push_back(designerHppPath.string());

    // 4. Generate or preserve <FormClass>.hpp / 生成或保留 <FormClass>.hpp
    const auto hppPath = root / "include" / options.targetNamespace / (options.formClassName + ".hpp");
    if (!compat::filesystem::exists(hppPath)) {
        WriteFileContent(hppPath, cr.userHeader);
        res.generatedFiles.push_back(hppPath.string());
    }

    // 5. Incrementally merge or generate <FormClass>.cpp / 增量合併或生成 <FormClass>.cpp
    const auto cppPath = root / "src" / (options.formClassName + ".cpp");
    if (!compat::filesystem::exists(cppPath)) {
        WriteFileContent(cppPath, cr.userSource);
        res.generatedFiles.push_back(cppPath.string());
    } else if (options.incrementalUserCode) {
        const auto existingContent = ReadFileContent(cppPath);
        if (existingContent.has_value()) {
            const std::string mergedContent = MergeUserSource(*existingContent, cr.userSource, options.formClassName);
            if (mergedContent != *existingContent) {
                WriteFileContent(cppPath, mergedContent);
                res.updatedFiles.push_back(cppPath.string());
            }
        }
    }

    // 6. Generate or repair src/main.cpp / 生成或修復 src/main.cpp
    if (options.generateMainCpp) {
        const auto mainCppPath = root / "src" / "main.cpp";
        const std::string formHeaderInclude = options.targetNamespace.empty()
            ? (options.formClassName + ".hpp")
            : (options.targetNamespace + "/" + options.formClassName + ".hpp");
        const std::string qualifiedFormClass = options.targetNamespace.empty()
            ? options.formClassName
            : (options.targetNamespace + "::" + options.formClassName);

        std::ostringstream oss;
        oss << "/**\n"
            << " * @file main.cpp\n"
            << " * @brief Application Entry Point\n"
            << " */\n\n"
            << "#include \"ui/CppUI.hpp\"\n"
            << "#include \"" << formHeaderInclude << "\"\n\n"
            << "int main() {\n"
            << "    auto form = std::make_shared<" << qualifiedFormClass << ">();\n"
            << "    return cppui::app::Application::Run(form);\n"
            << "}\n";
        const std::string mainCppContent = oss.str();

        if (!compat::filesystem::exists(mainCppPath)) {
            WriteFileContent(mainCppPath, mainCppContent);
            res.generatedFiles.push_back(mainCppPath.string());
        } else {
            const auto existingMain = ReadFileContent(mainCppPath);
            const bool shouldRepair = options.overwriteBuildFiles ||
                (existingMain.has_value() && IsLegacyBrokenMainCpp(*existingMain));
            if (shouldRepair && (!existingMain.has_value() || *existingMain != mainCppContent)) {
                WriteFileContent(mainCppPath, mainCppContent);
                res.updatedFiles.push_back(mainCppPath.string());
            }
        }
    }

    res.success = true;
    return res;
}

auto ProjectExporter::ExportMultiPageProject(
    const ProjectDocument& project,
    const ProjectExportOptions& options
) -> ExportResult {
    ExportResult res;
    if (project.GetDocumentCount() == 0U) {
        res.success = false;
        res.errorMessage = "ProjectDocument contains no documents to export.";
        return res;
    }

    const std::string targetNs = options.targetNamespace.empty()
        ? std::string(project.GetDefaultNamespace())
        : options.targetNamespace;
    const compat::filesystem::path root(options.outputDirectory);
    std::error_code ec;
    compat::filesystem::create_directories(targetNs.empty() ? (root / "include") : (root / "include" / targetNs), ec);
    compat::filesystem::create_directories(root / "src", ec);
    compat::filesystem::create_directories(root / "assets", ec);
    if (ec) {
        res.success = false;
        res.errorMessage = "Failed to create project directories: " + ec.message();
        return res;
    }

    codegen::FormCodegenPipeline pipeline;
    codegen::CMakeSnippetEmitter cmakeEmitter;
    std::vector<std::string> classNames;
    std::map<std::string, std::string> copiedAssets;

    const FormDocumentNode* const startupDoc = project.GetStartupDocument()
        ? project.GetStartupDocument()
        : project.GetDocument(0U);

    for (std::size_t i = 0U; i < project.GetDocumentCount(); ++i) {
        const FormDocumentNode* const srcDoc = project.GetDocument(i);
        if (!srcDoc) {
            continue;
        }
        const std::string clsName = srcDoc->GetSettings().className;
        classNames.push_back(clsName);

        FormDocumentNode exportDoc(srcDoc->GetSettings());
        if (srcDoc->GetRoot()) {
            auto clonedRoot = srcDoc->GetRoot()->Clone(false);
            ExportPictureBoxAssetsTailRec(clonedRoot.get(), root / "assets", copiedAssets, res.generatedFiles);
            exportDoc.SetRoot(std::move(clonedRoot));
        }

        codegen::CodegenOptions codegenOpts;
        codegenOpts.rootNamespace = targetNs;
        codegenOpts.formClassName = clsName;
        codegenOpts.projectName = options.projectName.empty()
            ? std::string(project.GetProjectName())
            : options.projectName;

        const auto codegenRes = pipeline.Generate(exportDoc, codegenOpts);
        if (!codegenRes.has_value()) {
            res.success = false;
            res.errorMessage = codegenRes.error().message;
            return res;
        }
        const auto& cr = *codegenRes;

        const auto includeDir = targetNs.empty() ? (root / "include") : (root / "include" / targetNs);
        const auto designerHppPath = includeDir / (clsName + ".designer.hpp");
        if (options.overwriteDesignerHpp || !compat::filesystem::exists(designerHppPath)) {
            WriteFileContent(designerHppPath, cr.designerHeader);
            res.generatedFiles.push_back(designerHppPath.string());
        }

        const auto hppPath = includeDir / (clsName + ".hpp");
        if (!compat::filesystem::exists(hppPath)) {
            WriteFileContent(hppPath, cr.userHeader);
            res.generatedFiles.push_back(hppPath.string());
        }

        const auto cppPath = root / "src" / (clsName + ".cpp");
        if (!compat::filesystem::exists(cppPath)) {
            WriteFileContent(cppPath, cr.userSource);
            res.generatedFiles.push_back(cppPath.string());
        } else if (options.incrementalUserCode) {
            const auto existingContent = ReadFileContent(cppPath);
            if (existingContent.has_value()) {
                const std::string mergedContent = MergeUserSource(*existingContent, cr.userSource, clsName);
                if (mergedContent != *existingContent) {
                    WriteFileContent(cppPath, mergedContent);
                    res.updatedFiles.push_back(cppPath.string());
                }
            }
        }
    }

    if (options.generateCMakeLists) {
        codegen::CodegenOptions cmakeOpts;
        cmakeOpts.rootNamespace = targetNs;
        cmakeOpts.projectName = options.projectName.empty()
            ? std::string(project.GetProjectName())
            : options.projectName;
        const std::string cmakeContent = cmakeEmitter.EmitMultiDocumentCMakeLists(classNames, cmakeOpts);
        const auto cmakePath = root / "CMakeLists.txt";
        if (!compat::filesystem::exists(cmakePath)) {
            WriteFileContent(cmakePath, cmakeContent);
            res.generatedFiles.push_back(cmakePath.string());
        } else if (options.overwriteBuildFiles) {
            WriteFileContent(cmakePath, cmakeContent);
            res.updatedFiles.push_back(cmakePath.string());
        }
    }

    if (options.generateMainCpp && startupDoc != nullptr) {
        const std::string startupClass = startupDoc->GetSettings().className;
        const bool startupIsPage = (startupDoc->GetSettings().documentKind == DocumentKind::Page);
        const std::string headerInclude = targetNs.empty()
            ? (startupClass + ".hpp")
            : (targetNs + "/" + startupClass + ".hpp");
        const std::string qualifiedClass = targetNs.empty()
            ? startupClass
            : (targetNs + "::" + startupClass);

        std::ostringstream oss;
        oss << "/**\n"
            << " * @file main.cpp\n"
            << " * @brief Application Entry Point\n"
            << " */\n\n"
            << "#include \"ui/CppUI.hpp\"\n"
            << "#include \"" << headerInclude << "\"\n\n"
            << "int main() {\n";
        if (startupIsPage) {
            oss << "    auto page = std::make_shared<" << qualifiedClass << ">();\n"
                << "    auto form = std::make_shared<cppui::app::PageHostForm>(page);\n"
                << "    return cppui::app::Application::Run(form);\n";
        } else {
            oss << "    auto form = std::make_shared<" << qualifiedClass << ">();\n"
                << "    return cppui::app::Application::Run(form);\n";
        }
        oss << "}\n";

        const auto mainCppPath = root / "src" / "main.cpp";
        if (!compat::filesystem::exists(mainCppPath)) {
            WriteFileContent(mainCppPath, oss.str());
            res.generatedFiles.push_back(mainCppPath.string());
        } else if (options.overwriteBuildFiles) {
            WriteFileContent(mainCppPath, oss.str());
            res.updatedFiles.push_back(mainCppPath.string());
        }
    }

    res.success = true;
    return res;
}

auto ProjectExporter::SaveMultiPageProjectJson(
    const ProjectDocument& project,
    const compat::string_view filePath
) -> bool {
    const auto res = ProjectSerializer::Serialize(project);
    if (!res.has_value()) {
        return false;
    }
    return WriteFileContent(compat::filesystem::path(std::string(filePath)), *res);
}

auto ProjectExporter::LoadMultiPageProjectJson(
    const compat::string_view filePath
) -> compat::expected<std::unique_ptr<ProjectDocument>, DesignerError> {
    const auto content = ReadFileContent(compat::filesystem::path(std::string(filePath)));
    if (!content.has_value()) {
        DesignerError err;
        err.code = DesignerErrorCode::DeserializationError;
        err.message = "Failed to open project file: " + std::string(filePath);
        return compat::unexpected(std::move(err));
    }
    return ProjectSerializer::Deserialize(*content);
}

auto ProjectExporter::SaveProjectJson(
    const FormDocumentNode& doc,
    const compat::string_view filePath
) -> bool {
    const auto res = FormSerializer::Serialize(doc);
    if (!res.has_value()) {
        return false;
    }
    return WriteFileContent(compat::filesystem::path(std::string(filePath)), *res);
}

auto ProjectExporter::LoadProjectJson(
    const compat::string_view filePath
) -> compat::expected<std::unique_ptr<FormDocumentNode>, DesignerError> {
    const auto content = ReadFileContent(compat::filesystem::path(std::string(filePath)));
    if (!content.has_value()) {
        DesignerError err;
        err.code = DesignerErrorCode::DeserializationError;
        err.message = "Failed to open project file: " + std::string(filePath);
        return compat::unexpected(std::move(err));
    }

    return FormSerializer::Deserialize(*content);
}

} // namespace exporter
} // namespace designer
} // namespace cppui
