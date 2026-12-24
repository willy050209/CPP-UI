// filepath: include/ui/designer/exporter/ProjectExporter.hpp
/**
 * @file ProjectExporter.hpp
 * @brief Complete standalone CMake project exporter and incremental user source code merger.
 *        CPPUI Designer 完整 CMake 專案匯出引擎與增量使用者代碼保護器。
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "compat/Compat.hpp"
#include "ui/core/Exports.hpp"
#include "ui/designer/ast/AstTypes.hpp"
#include "ui/designer/ast/FormDocumentNode.hpp"
#include "ui/designer/ast/ProjectDocument.hpp"

namespace cppui {
namespace designer {
namespace exporter {

/// <summary>
/// Configuration options for standalone CMake project export.
/// 專案匯出設定選項 (ProjectExportOptions)。
/// </summary>
struct CPPUI_API ProjectExportOptions {
    // Target output root directory / 目標輸出根目錄
    std::string outputDirectory = "./ExportedProject";
    // Exported CMake project name / 匯出之 CMake 專案名稱
    std::string projectName = "MyCppUIApp";
    // Generated form C++ class name / 表單類別名稱
    std::string formClassName = "MainForm";
    // Target C++ namespace / 目標命名空間
    std::string targetNamespace = "MyApp";
    // Always regenerate .designer.hpp / 是否覆寫 .designer.hpp
    bool overwriteDesignerHpp = true;
    // Merge new stubs incrementally into user .cpp / 是否增量合併使用者程式碼
    bool incrementalUserCode = true;
    // Generate src/main.cpp if missing / 是否生成 src/main.cpp
    bool generateMainCpp = true;
    // Generate CMakeLists.txt if missing / 是否生成 CMakeLists.txt
    bool generateCMakeLists = true;
    // Overwrite existing CMakeLists.txt and src/main.cpp even if customized / 是否強制覆寫既有 CMakeLists.txt 與 src/main.cpp
    bool overwriteBuildFiles = false;
    // Generate .gitignore if missing / 是否生成 .gitignore
    bool generateGitignore = true;
};

/// <summary>
/// Result summary returned by ProjectExporter::ExportProject.
/// 專案匯出執行結果 (ExportResult)。
/// </summary>
struct CPPUI_API ExportResult {
    // True if export completed without error / 匯出是否成功
    bool success = true;
    // Newly created or overwritten file paths / 新生成或覆寫之檔案路徑清單
    std::vector<std::string> generatedFiles;
    // Incrementally merged file paths / 增量更新之檔案路徑清單
    std::vector<std::string> updatedFiles;
    // Error description on failure / 失敗時之錯誤訊息
    std::string errorMessage;
};

/// <summary>
/// Standalone CMake project export engine (ProjectExporter).
/// Generates full CMake directory structure, regenerates .designer.hpp,
/// and incrementally merges event handler stubs into user .cpp without overwriting custom logic.
/// 專案匯出引擎 (ProjectExporter)，負責建構完整 CMake 專案目錄樹，
/// 針對 .designer.hpp 進行全量更新，並對使用者實作檔 (.cpp) 採取增量追加 Stub，絕不覆蓋既有業務邏輯。
/// </summary>
class CPPUI_API ProjectExporter {
public:
    /// <summary>
    /// Exports a FormDocumentNode AST into a standalone CMake project directory tree.
    /// 將 AST 表單文件匯出為完整之獨立 CMake 專案目錄。
    /// </summary>
    /// <param name="doc">Form document AST. / 表單文件 AST。</param>
    /// <param name="options">Export configuration options. / 匯出設定選項。</param>
    /// <returns>ExportResult summary. / 匯出結果結構。</returns>
    COMPAT_NODISCARD static auto ExportProject(
        const FormDocumentNode& doc,
        const ProjectExportOptions& options
    ) -> ExportResult;

    /// <summary>
    /// Exports a multi-window / multi-page ProjectDocument into a unified standalone CMake project.
    /// 將多視窗／多頁面 ProjectDocument 匯出為單一獨立 CMake 專案目錄。
    /// </summary>
    /// <param name="project">Project document containing Form and Page documents. / 多頁面專案文件。</param>
    /// <param name="options">Export configuration options. / 匯出設定選項。</param>
    /// <returns>ExportResult summary. / 匯出結果結構。</returns>
    COMPAT_NODISCARD static auto ExportMultiPageProject(
        const ProjectDocument& project,
        const ProjectExportOptions& options
    ) -> ExportResult;

    /// <summary>
    /// Saves a ProjectDocument as a deterministic v2.0.0 .cppui.json project file.
    /// 將多頁面 ProjectDocument 儲存為確定性 v2.0.0 .cppui.json 專案檔。
    /// </summary>
    /// <param name="project">Project document. / 專案文件。</param>
    /// <param name="filePath">Destination file path. / 目標檔案路徑。</param>
    /// <returns>True if written successfully. / 若寫入成功回傳 true。</returns>
    static auto SaveMultiPageProjectJson(
        const ProjectDocument& project,
        compat::string_view filePath
    ) -> bool;

    /// <summary>
    /// Loads a v2.0.0 multi-page or v1.0.0 single-form .cppui.json file into a ProjectDocument.
    /// 從磁碟載入 v2.0.0 多頁面或 v1.0.0 單表單 .cppui.json 至 ProjectDocument。
    /// </summary>
    /// <param name="filePath">Source file path. / 檔案路徑。</param>
    /// <returns>ProjectDocument unique_ptr or DesignerError. / 還原之專案文件或錯誤資訊。</returns>
    COMPAT_NODISCARD static auto LoadMultiPageProjectJson(
        compat::string_view filePath
    ) -> compat::expected<std::unique_ptr<ProjectDocument>, DesignerError>;

    /// <summary>
    /// Incrementally merges newly generated event handler stubs into an existing user .cpp source.
    /// 增量合併使用者原始碼 (User Code Merger)，保留既有代碼並安全追加尚未實作之事件處理函式 Stub。
    /// </summary>
    /// <param name="existingSource">Existing .cpp source string. / 既有 .cpp 原始碼字串。</param>
    /// <param name="newGeneratedSource">Newly generated .cpp snippet. / 新生成之 .cpp 程式碼片段。</param>
    /// <param name="className">Form class name (e.g. "MainForm"). / 表單類別名稱。</param>
    /// <returns>Merged complete source string. / 合併後之完整原始碼字串。</returns>
    COMPAT_NODISCARD static auto MergeUserSource(
        compat::string_view existingSource,
        compat::string_view newGeneratedSource,
        compat::string_view className
    ) -> std::string;

    /// <summary>
    /// Saves a FormDocumentNode AST as a deterministic .cppui.json project file.
    /// 將 AST 表單儲存為確定性 .cppui.json 專案檔。
    /// </summary>
    /// <param name="doc">Form document AST. / 表單文件 AST。</param>
    /// <param name="filePath">Destination file path. / 目標檔案路徑。</param>
    /// <returns>True if written successfully. / 若成功寫入傳回 true。</returns>
    static auto SaveProjectJson(
        const FormDocumentNode& doc,
        compat::string_view filePath
    ) -> bool;

    /// <summary>
    /// Loads a .cppui.json project file from disk and reconstructs the FormDocumentNode AST.
    /// 從磁碟載入 .cppui.json 專案檔並重建成 AST 表單文件。
    /// </summary>
    /// <param name="filePath">Source file path. / 檔案路徑。</param>
    /// <returns>Reconstructed FormDocumentNode or structured DesignerError. / 還原成功之表單文件根節點，失敗傳回結構化錯誤。</returns>
    COMPAT_NODISCARD static auto LoadProjectJson(
        compat::string_view filePath
    ) -> compat::expected<std::unique_ptr<FormDocumentNode>, DesignerError>;
};

} // namespace exporter
} // namespace designer
} // namespace cppui
